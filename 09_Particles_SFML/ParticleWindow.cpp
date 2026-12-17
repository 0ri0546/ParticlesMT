#include "ParticleWindow.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>

#include "../Common/HardwareInfo.h"
#include "../Common/Profiler.h"
#include "../Common/ScreenCapture.h"

ParticleWindow::ParticleWindow(const ParticleAppSettings& _settings, const bool _enableConflictual)
	: settings(_settings),
	simulation(_settings.simulation, _settings.seed),
	blackHoleRenderer(_settings.simulation),
	blackHoleSystem(const_cast<std::vector<Particle>&>(simulation.GetParticles())),
	window(sf::VideoMode({ static_cast<unsigned int>(_settings.simulation.worldWidth), static_cast<unsigned int>(_settings.simulation.worldHeight) }),
		_settings.title + " - Multithreading C++", sf::Style::Titlebar | sf::Style::Close),
	challenge("particules", _settings.challengeMinimumStep),
	trace("trace_particules.json", _settings.traceFrames),
	threadCount(HardwareInfo::DefaultThreadCount())
{
	window.setVerticalSyncEnabled(false); // Sinon les FPS sont bloqués à la fréquence de l'écran
	cinematicView = window.getDefaultView();
	if (!hud.Load())
	{
		cout << "Police introuvable : HUD desactive" << endl;
	}
	simulation.Reset(settings.windowCount);

	enableConflictual = _enableConflictual;
	if (enableConflictual)
	{
		simulation.SpawnConflictualPair();
	}
	ApplyThreading();
}

int ParticleWindow::Run(const int _autoCaptureFrame)
{
	Profiler::SetThreadName("Main");
	frameStart = chrono::steady_clock::now();

	while (window.isOpen())
	{
		HandleEvents();
		if (!paused)
		{
			simulation.Step(settings.deltaTime, ReadMouse(), profile);

			if (enableConflictual)
			{
				if (magneticAttractionEnabled)
				{
					simulation.ApplyConflictualAttraction(settings.deltaTime);
				}

				if (!conflictualEncounterStarted && simulation.AreConflictualTouching())
				{
					conflictualEncounterStarted = true;
					paused = true;

					StartCinematicZoom();
				}
			}
		}
		UpdateCinematicZoom();

		if (conflictualEncounterStarted && !cinematicZoomActive && !battleStarted && !duelBannerActive)
		{
			duelBannerActive = true;
			duelBannerElapsed = 0.f;
		}

		if (duelBannerActive)
		{
			constexpr float DUEL_BANNER_DURATION = 10.0f;

			duelBannerElapsed += settings.deltaTime;

			if (duelBannerElapsed >= DUEL_BANNER_DURATION)
			{
				duelBannerActive = false;

				battleSystem.Start();
				battleStarted = true;
			}
		}

		if (battleStarted)
		{
			battleSystem.Update(settings.deltaTime);
		}

		if (battleStarted)
		{
			battleSystem.Update(settings.deltaTime);
		}

		{
			blackHoleActive = blackHoleSystem.Update(window, settings.deltaTime, blackHoleRenderer.GetRadius());
			blackHoleRenderer.Update(window, blackHoleSystem.GetIngested());
		}

		renderer.BuildVertices(simulation, vertices, profile);
		Render(_autoCaptureFrame);
		EndFrame();
	}

	if (challenge.GetBest() > 0)
	{
		cout << "Record du defi : " << challenge.GetBest() << " particules a 60 FPS" << endl;
	}
	return EXIT_SUCCESS;
}

void ParticleWindow::HandleEvents()
{
	while (const optional<sf::Event> _event = window.pollEvent())
	{
		if (_event->is<sf::Event::Closed>())
		{
			window.close();
		}
		else if (const sf::Event::KeyPressed* _key = _event->getIf<sf::Event::KeyPressed>())
		{
			HandleKey(_key->code);
		}
		else if (const sf::Event::MouseButtonPressed* _mouse = _event->getIf<sf::Event::MouseButtonPressed>())
		{
			if (_mouse->button == sf::Mouse::Button::Left && battleStarted && battleSystem.IsFinished())
			{
				const sf::Vector2f _mousePosition(static_cast<float>(_mouse->position.x), static_cast<float>(_mouse->position.y));

				if (battleRenderer.IsReturnButtonClicked(_mousePosition, window.getSize()))
				{
					ReturnToSimulation();
				}
			}
		}
	}
}

void ParticleWindow::HandleKey(const sf::Keyboard::Key _key)
{
	switch (_key)
	{
	case sf::Keyboard::Key::Escape:
		window.close();
		break;
	case sf::Keyboard::Key::M:
		multithreaded = !multithreaded;
		ApplyThreading();
		break;
	case sf::Keyboard::Key::Up:
	case sf::Keyboard::Key::Add:
		threadCount = min(threadCount + 1, 64);
		ApplyThreading();
		break;
	case sf::Keyboard::Key::Down:
	case sf::Keyboard::Key::Subtract:
		threadCount = max(threadCount - 1, 1);
		ApplyThreading();
		break;
	case sf::Keyboard::Key::R:
		simulation.Reset(settings.windowCount);

		if (enableConflictual)
		{
			simulation.SpawnConflictualPair();
		}

		conflictualEncounterStarted = false;
		magneticAttractionEnabled = false;

		ResetCinematicZoom();

		battleStarted = false;
		duelBannerActive = false;
		duelBannerElapsed = 0.f;

		battleSystem.Start();
		paused = false;

		challenge.Stop();
		break;
	case sf::Keyboard::Key::C:
		if (challenge.IsActive())
		{
			challenge.Stop();
		}
		else
		{
			simulation.Reset(settings.challengeStartCount); // Le défi part de peu et monte
			challenge.Start();
		}
		break;
	case sf::Keyboard::Key::T:
		message = trace.Start();
		break;
	case sf::Keyboard::Key::Space:
		paused = !paused;
		break;
	case sf::Keyboard::Key::F12:
		screenshotRequested = true;
		break;
	case sf::Keyboard::Key::D:
	{
		if (enableConflictual)
		{
			magneticAttractionEnabled = !magneticAttractionEnabled;
		}
		break;
	}
	default:
		break;
	}
}

MouseInput ParticleWindow::ReadMouse() const
{
	MouseInput _mouse;
	const sf::Vector2i _pixel = sf::Mouse::getPosition(window);
	_mouse.position = { static_cast<float>(_pixel.x), static_cast<float>(_pixel.y) };
	if (window.hasFocus() && sf::Mouse::isButtonPressed(sf::Mouse::Button::Left))
	{
		_mouse.direction = 1;
	}
	else if (window.hasFocus() && sf::Mouse::isButtonPressed(sf::Mouse::Button::Right))
	{
		_mouse.direction = -1;
	}
	return _mouse;
}

void ParticleWindow::Render(const int _autoCaptureFrame)
{
	/* SFML dessine depuis le thread principal uniquement */
	StageScope _scope(profile, "Rendu");
	window.clear(sf::Color(15, 35, 64));

	if (conflictualEncounterStarted)
		window.setView(cinematicView);

	window.draw(vertices);

	window.setView(window.getDefaultView());

	if (!conflictualEncounterStarted && blackHoleActive)
	{
		blackHoleRenderer.Draw(window);
	}

	if (duelBannerActive)
	{
		battleRenderer.DrawDuelBanner(window);
	}

	if (battleStarted)
	{
		battleRenderer.Draw(window, battleSystem);
	}

	if (battleStarted)
	{
		battleRenderer.Draw(window, battleSystem);
	}

	HudInfo _info;
	_info.title = settings.title;
	_info.lines.push_back(to_string(simulation.GetCount()) + " particules   " + challenge.GetStatus());
	_info.lines.push_back(simulation.GetStatsLine());
	_info.lines.push_back("Mode : " + simulation.GetModeLabel());
	if (!message.empty())
	{
		_info.lines.push_back(message);
	}
	_info.controls = "M mono/multi   Haut/Bas threads   C defi   T trace   R reset\nEspace pause   F12 capture   Clic gauche attire, clic droit repousse\nClic molette black hole";
	if (enableConflictual)
	{
		_info.controls += "\nD Approcher Conflictual";
	}
	hud.Draw(window, _info, profile);

	++frameIndex;
	if (screenshotRequested || frameIndex == _autoCaptureFrame)
	{
		screenshotRequested = false;
		message = ScreenCapture::Save(window, "capture_particules.png");
		if (frameIndex == _autoCaptureFrame)
		{
			window.close();
		}
	}
	window.display();
}

void ParticleWindow::EndFrame()
{
	const auto _now = chrono::steady_clock::now();
	const double _frameMs = chrono::duration<double, milli>(_now - frameStart).count();
	frameStart = _now;
	profile.EndFrame(_frameMs);

	const int _toAdd = challenge.Update(_frameMs, simulation.GetCount());
	if (_toAdd > 0)
	{
		simulation.AddParticles(_toAdd);
	}

	const string _traceMessage = trace.EndFrame();
	if (!_traceMessage.empty())
	{
		message = _traceMessage;
	}
}

void ParticleWindow::ApplyThreading()
{
	simulation.SetThreading(multithreaded, threadCount);
}

void ParticleWindow::StartCinematicZoom()
{
	const vector<Particle>& _particles = simulation.GetParticles();

	sf::Vector2f _center(0.f, 0.f);
	int _count = 0;

	for (const Particle& _particle : _particles)
	{
		if (_particle.material == Material::Conflictual)
		{
			_center += _particle.position;
			++_count;
		}
	}

	if (_count == 0)
		return;

	_center /= static_cast<float>(_count);

	const sf::View _defaultView = window.getDefaultView();

	cinematicStartCenter = _defaultView.getCenter();
	cinematicTargetCenter = _center;

	cinematicStartSize = _defaultView.getSize();
	cinematicTargetSize = cinematicStartSize * 0.25f;

	cinematicZoomElapsed = 0.f;
	cinematicLastUpdate = chrono::steady_clock::now();

	cinematicZoomActive = true;
	cinematicView = _defaultView;
}

void ParticleWindow::UpdateCinematicZoom()
{
	if (!cinematicZoomActive)
		return;

	constexpr float ZOOM_DURATION = 2.5f;
	const auto _now = chrono::steady_clock::now();
	const float _deltaTime = chrono::duration<float>(_now - cinematicLastUpdate).count();

	cinematicLastUpdate = _now;
	cinematicZoomElapsed += _deltaTime;

	const float _t = clamp(cinematicZoomElapsed / ZOOM_DURATION, 0.f, 1.f);

	const float _eased = _t * _t * (3.f - 2.f * _t);
	const sf::Vector2f _center = cinematicStartCenter + (cinematicTargetCenter - cinematicStartCenter) * _eased;
	const sf::Vector2f _size = cinematicStartSize + (cinematicTargetSize - cinematicStartSize) * _eased;

	cinematicView.setCenter(_center);
	cinematicView.setSize(_size);

	if (_t >= 1.f)
	{
		cinematicZoomActive = false;
	}
}

void ParticleWindow::ResetCinematicZoom()
{
	cinematicZoomActive = false;
	cinematicZoomElapsed = 0.f;

	cinematicView = window.getDefaultView();
	window.setView(window.getDefaultView());
}

void ParticleWindow::ReturnToSimulation()
{
	if (!battleStarted || !battleSystem.IsFinished())
		return;

	const bool _loserIsA = !battleSystem.IsWinnerA();
	simulation.RemoveConflictualLoser(_loserIsA);
	battleStarted = false;
	conflictualEncounterStarted = false;
	ResetCinematicZoom();
	duelBannerActive = false;
	duelBannerElapsed = 0.f;
	paused = false;
}