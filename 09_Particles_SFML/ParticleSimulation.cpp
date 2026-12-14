#include "ParticleSimulation.h"

#include "../Common/ThreadPool.h"

#include <algorithm>
#include <cmath>

ParticleSimulation::ParticleSimulation(const SimulationSettings& _settings, const unsigned int _seed)
	: settings(_settings), seed(_seed), random(_seed), stats(_settings.radius)
{
	grid.Configure(settings.worldWidth, settings.worldHeight, settings.radius * 2.0f);
}

void ParticleSimulation::Reset(const int _count)
{
	random.seed(seed); // Même graine = même scène : indispensable pour comparer mono et multi
	turbulenceNoise.reset();
	particles.clear();
	AddParticles(_count);
}

void ParticleSimulation::AddParticles(const int _count)
{
	/*
	* Les nouvelles particules apparaissent en haut, rangées en lignes SANS se chevaucher :
	* deux particules créées l'une sur l'autre se repousseraient violemment et tout exploserait.
	* Les premières lignes créées sont de la glu, le reste du sable.
	*/
	const float _spacing = settings.radius * 2.0f + 0.5f;
	const int _columns = static_cast<int>((settings.worldWidth - settings.radius * 2.0f) / _spacing);
	const int _rows = static_cast<int>(settings.worldHeight / _spacing);
	settings.gooCount = static_cast<int>(_count * settings.gooFraction);
	uniform_real_distribution<float> _jitter(-0.2f, 0.2f);
	uniform_real_distribution<float> _speed(-0.5f, 0.5f);
	particles.reserve(_count);

	for (int _index = 0; _index < _count; ++_index)
	{
		const int _column = _index % _columns;
		const int _row = (_index / _columns) % _rows;
		Particle _particle;
		_particle.position = { settings.radius + 0.5f + _column * _spacing + _jitter(random), settings.radius + 0.5f + _row * _spacing + _jitter(random) };
		_particle.previousPosition = _particle.position - sf::Vector2f(_speed(random), _speed(random));
		_particle.material = _index < settings.gooCount ? Material::Goo : Material::Sand;
		particles.emplace_back(_particle);
	}
}


void ParticleSimulation::SetThreading(const bool _multithreaded, const int _threadCount)
{
	multithreaded = _multithreaded;
	threadCount = max(1, _threadCount);

	if (!multithreaded)
	{
		pool.reset();
		poolThreadCount = 0;
		return;
	}

	if (pool && poolThreadCount == threadCount)
		return;

	pool = make_unique<ThreadPool>(threadCount);
	poolThreadCount = threadCount;
}


string ParticleSimulation::GetModeLabel() const
{
	if (!multithreaded)
	{
		return "Mono";
	}
	return "Multi, " + to_string(threadCount) + " threads";
}

void ParticleSimulation::Step(const float _deltaTime, const MouseInput& _mouse, FrameProfile& _profile)
{
	/*
	* TODO : quand multithreaded est vrai, répartir le travail sur threadCount threads.
	* Le mode mono doit rester disponible : le test compare les deux.
	*/
	const float _subDeltaTime = _deltaTime / settings.substeps;
	lastSubDeltaTime = _subDeltaTime;
	stats.Reset();

	for (int _substep = 0; _substep < settings.substeps; ++_substep)
	{
		{
			StageScope _scope(_profile, "Integration");
			Integrate(_subDeltaTime, _mouse);
		}
		{
			StageScope _scope(_profile, "Grille");
			BuildGrid();
		}
		{
			StageScope _scope(_profile, "Collisions");
			SolveCollisions();
		}
	}
}

float Q_rsqrt(float number)
{
	long i;
	float x2, y;
	const float threehalfs = 1.5F;

	x2 = number * 0.5F;
	y = number;
	i = *(long*)&y;                       // evil floating point bit level hacking
	i = 0x5f3759df - (i >> 1);               // what the fuck? 
	y = *(float*)&i;
	y = y * (threehalfs - (x2 * y * y));   // 1st iteration
	//	y  = y * ( threehalfs - ( x2 * y * y ) );   // 2nd iteration, this can be removed

	return y;
}

void ParticleSimulation::Integrate(const float _subDeltaTime, const MouseInput& _mouse)
{
	const float _mouseRadiusSquared = settings.mouseRadius * settings.mouseRadius;

	for (Particle& _particle : particles)
	{
		sf::Vector2f _acceleration(0.0f, settings.gravity);

		if (_mouse.direction != 0)
		{
			const sf::Vector2f _toMouse = _mouse.position - _particle.position;
			const float _distanceSquared = _toMouse.x * _toMouse.x + _toMouse.y * _toMouse.y;
			if (_distanceSquared < _mouseRadiusSquared && _distanceSquared > 1.0f)
			{
				_acceleration += _toMouse * Q_rsqrt(_distanceSquared) * settings.mouseForce * static_cast<float>(_mouse.direction);
			}
		}

		/* Verlet : nouvelle position = position + vitesse + accélération * dt² */
		sf::Vector2f _velocity = (_particle.position - _particle.previousPosition) * settings.damping;

		/* Vitesse plafonnée à un rayon par sous-pas : une particule ne traverse jamais sa voisine */
		const float _stepSquared = _velocity.x * _velocity.x + _velocity.y * _velocity.y;
		if (_stepSquared > settings.radius * settings.radius)
		{
			_velocity *= settings.radius * Q_rsqrt(_stepSquared);
		}
		_particle.previousPosition = _particle.position;
		_particle.position += _velocity + _acceleration * (_subDeltaTime * _subDeltaTime);
	}
}

void ParticleSimulation::BuildGrid()
{
	grid.Build(static_cast<int>(particles.size()), [this](const int _index) { return particles[_index].position; });
}

void ParticleSimulation::MonoSolveCollisions()
{
	const float _minDistance = settings.radius * 2.0f;
	const float _minDistanceSquared = _minDistance * _minDistance;
	const float _reach = _minDistance * settings.gooReach;
	const float _reachSquared = _reach * _reach;

	for (int _index = 0; _index < static_cast<int>(particles.size()); ++_index)
	{
		const int _cellX = grid.CellX(grid.CellOf(_index));
		const int _cellY = grid.CellY(grid.CellOf(_index));

		/* La cellule de la particule et ses 8 voisines */
		for (int _y = max(_cellY - 1, 0); _y <= min(_cellY + 1, grid.GetRowCount() - 1); ++_y)
		{
			for (int _x = max(_cellX - 1, 0); _x <= min(_cellX + 1, grid.GetColumnCount() - 1); ++_x)
			{
				const int _cell = grid.CellAt(_x, _y);
				for (int _slot = grid.CellBegin(_cell); _slot < grid.CellEnd(_cell); ++_slot)
				{
					const int _other = grid.ItemAt(_slot);

					if (_other <= _index)
					{
						continue; // Chaque paire une seule fois
					}

					auto& _particle = particles[_index];
					auto& _otherParticle = particles[_other];

					sf::Vector2f _delta = _particle.position - _otherParticle.position;
					const float _distanceSquared = _delta.x * _delta.x + _delta.y * _delta.y;
					const float _distance = sqrt(_distanceSquared);

					if (_distanceSquared < _minDistanceSquared && _distanceSquared > 1e-6f)
					{
						/* Chacune recule de la moitié du chevauchement */
						const float _overlap = _minDistance - _distance;
						const sf::Vector2f _push = _delta / _distance * (0.5f * _overlap);
						_particle.position += _push;
						_otherParticle.position -= _push; // On écrit dans _index ET dans l'autre particule
						stats.Record(_overlap);
					}

					// Cohesion here
					if (_particle.material != Material::Goo)
					{
						continue;
					}

					_delta = -_delta;
					if (_distanceSquared < _reachSquared && _distanceSquared > _minDistance * _minDistance)
					{
						const sf::Vector2f _pull = _delta / _distance * (settings.gooStrength * (_distance - _minDistance));
						_particle.position += _pull;
						_otherParticle.position -= _pull;
					}
				}
			}
		}
	}

	for (Particle& _particle : particles)
	{
		KeepInWorld(_particle);
	}
}


void ParticleSimulation::MultiSolveCollisions()
{
	const int count = static_cast<int>(particles.size());

	if (count == 0)
		return;

	const float minDistance = settings.radius * 2.0f;
	const float minDistanceSquared = minDistance * minDistance;
	const float reach = minDistance * settings.gooReach;
	const float reachSquared = reach * reach;
	const float gooStrength = settings.gooStrength;

	const int columns = grid.GetColumnCount();
	const int rows = grid.GetRowCount();

	constexpr int batchSize = 128;
	const int batchCount = (count + batchSize - 1) / batchSize;

	using CollisionPair = std::pair<int, int>;
	std::vector<std::vector<CollisionPair>> localPairs(batchCount);

	pool->ParallelFor(
		count,
		batchSize,
		[&](int batch, int begin, int end)
		{
			auto& pairs = localPairs[batch];
			pairs.reserve(end - begin);

			for (int index = begin; index < end; ++index)
			{
				const int cell = grid.CellOf(index);

				const int cellX = cell % columns;
				const int cellY = cell / columns;

				const int minX = std::max(cellX - 1, 0);
				const int maxX = std::min(cellX + 1, columns - 1);

				const int minY = std::max(cellY - 1, 0);
				const int maxY = std::min(cellY + 1, rows - 1);

				for (int y = minY; y <= maxY; ++y)
				{
					const int rowOffset = y * columns;

					for (int x = minX; x <= maxX; ++x)
					{
						const int neighbourCell = rowOffset + x;

						const int cellBegin = grid.CellBegin(neighbourCell);
						const int cellEnd = grid.CellEnd(neighbourCell);

						for (int slot = cellBegin; slot < cellEnd; ++slot)
						{
							const int other = grid.ItemAt(slot);

							if (other <= index)
								continue;

							pairs.emplace_back(index, other);
						}
					}
				}
			}
		}
	);

	// Cohesion here
	for (const auto& batchPairs : localPairs)
	{
		for (const auto& [index, other] : batchPairs)
		{
			Particle& particle = particles[index];
			Particle& otherParticle = particles[other];

			const bool isGoo = particle.material == Material::Goo;

			sf::Vector2f delta = particle.position - otherParticle.position;

			const float distanceSquared = delta.x * delta.x + delta.y * delta.y;
			const bool collision = distanceSquared < minDistanceSquared && distanceSquared > 1e-6f;
			const bool cohesion = isGoo && distanceSquared < reachSquared && distanceSquared > minDistanceSquared;

			if (!collision && !cohesion)
				continue;

			const float distance = std::sqrt(distanceSquared);

			if (collision)
			{
				const float overlap = minDistance - distance;
				const sf::Vector2f push = delta / distance * (0.5f * overlap);

				particle.position += push;
				otherParticle.position -= push;

				stats.Record(overlap);
			}

			if (cohesion)
			{
				delta = -delta;
				const sf::Vector2f pull = delta / distance * (gooStrength * (distance - minDistance));

				particle.position += pull;
				otherParticle.position -= pull;
			}
		}
	}

	for (Particle& particle : particles)
		KeepInWorld(particle);
}


void ParticleSimulation::SolveCollisions()
{
	if (!multithreaded) MonoSolveCollisions();
	else MultiSolveCollisions();
}

void ParticleSimulation::KeepInWorld(Particle& _particle) const
{
	const float _radius = settings.radius;
	_particle.position.x = clamp(_particle.position.x, _radius, settings.worldWidth - _radius);
	_particle.position.y = clamp(_particle.position.y, _radius, settings.worldHeight - _radius);
}

uint64_t ParticleSimulation::GetChecksum() const
{
	/* FNV-1a sur les octets des particules : le moindre bit différent change l'empreinte */
	uint64_t _hash = 1469598103934665603ull;
	const unsigned char* _bytes = reinterpret_cast<const unsigned char*>(particles.data());
	for (size_t _index = 0; _index < particles.size() * sizeof(Particle); ++_index)
	{
		_hash = (_hash ^ _bytes[_index]) * 1099511628211ull;
	}
	return _hash;
}
