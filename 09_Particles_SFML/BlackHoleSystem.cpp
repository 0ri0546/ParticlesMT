#include "BlackHoleSystem.h"

#include <ranges>

BlackHoleSystem::BlackHoleSystem(std::vector<Particle>& _particles) : 
	particles(_particles), m_ingestedParticles(0) {}

bool BlackHoleSystem::Update(sf::RenderWindow& _window, float _deltaTime, float _radius)
{
	bool _ret = false;

	const int DESTRUCT_IOTA = _radius / 2.0f;
	const int PULL_IOTA = _radius;

	if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Middle))
	{
		const sf::Vector2i _mousePos = sf::Mouse::getPosition(_window);
		const sf::Vector2f _mouse(_mousePos);
		_ret = true;

		const auto _inRange = [&_mouse](const Particle& _p, const auto _range)
		{
			return std::abs(_mouse.x - _p.position.x) < _range &&
				std::abs(_mouse.y - _p.position.y) < _range;
		};

		// 1. Remove everything in the destructive range
		m_ingestedParticles += std::erase_if(particles, [&](const Particle& _p)
		{
			return _inRange(_p, DESTRUCT_IOTA);
		});

		// 2. Pull the survivors
		for (auto& _particle : particles)
		{
			if (_inRange(_particle, PULL_IOTA))
			{
				_particle.position -= (_particle.position - _mouse) * _deltaTime;
			}
		}
	}

	return _ret;
}