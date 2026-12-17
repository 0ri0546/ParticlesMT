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
	random.seed(seed);
	turbulenceNoise.reset();
	particles.clear();
	conflictualIndices = { -1, -1 };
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

namespace
{
	constexpr int CollisionBandCount = 21;

	struct CollisionParams
	{
		float minDistance = 0.0f;
		float minDistanceSquared = 0.0f;
		float reachSquared = 0.0f;
		float gooStrength = 0.0f;
	};

	inline CollisionParams MakeCollisionParams(const SimulationSettings& _settings)
	{
		CollisionParams _params;
		_params.minDistance = _settings.radius * 2.0f;
		_params.minDistanceSquared = _params.minDistance * _params.minDistance;
		const float _reach = _params.minDistance * _settings.gooReach;
		_params.reachSquared = _reach * _reach;
		_params.gooStrength = _settings.gooStrength;
		return _params;
	}

	inline void ResolvePair(Particle& _particle, Particle& _other, const CollisionParams& _params, ContactStats& _stats, const bool _recordStats)
	{
		const bool _isGoo = _particle.material == Material::Goo;
		sf::Vector2f _delta = _particle.position - _other.position;
		const float _distanceSquared = _delta.x * _delta.x + _delta.y * _delta.y;
		const bool _collision = _distanceSquared < _params.minDistanceSquared && _distanceSquared > 1e-6f;
		const bool _cohesion = _isGoo && _distanceSquared < _params.reachSquared && _distanceSquared > _params.minDistanceSquared;
		if (!_collision && !_cohesion)
		{
			return;
		}

		const float _distance = std::sqrt(_distanceSquared);
		if (_collision)
		{
			const float _overlap = _params.minDistance - _distance;
			const sf::Vector2f _push = _delta / _distance * (0.5f * _overlap);
			_particle.position += _push;
			_other.position -= _push;
			if (_recordStats)
			{
				_stats.Record(_overlap);
			}
		}

		if (_cohesion)
		{
			_delta = -_delta;
			const sf::Vector2f _pull = _delta / _distance * (_params.gooStrength * (_distance - _params.minDistance));
			_particle.position += _pull;
			_other.position -= _pull;
		}
	}

	inline void ResolveSameCell(vector<Particle>& _particles, const UniformGrid& _grid, const int _cell,
		const CollisionParams& _params, ContactStats& _stats, const bool _recordStats)
	{
		const int _begin = _grid.CellBegin(_cell);
		const int _end = _grid.CellEnd(_cell);
		for (int _a = _begin; _a < _end; ++_a)
		{
			const int _indexA = _grid.ItemAt(_a);
			for (int _b = _a + 1; _b < _end; ++_b)
			{
				const int _indexB = _grid.ItemAt(_b);
				ResolvePair(_particles[_indexA], _particles[_indexB], _params, _stats, _recordStats);
			}
		}
	}

	inline void ResolveTwoCells(vector<Particle>& _particles, const UniformGrid& _grid, const int _cellA, const int _cellB,
		const CollisionParams& _params, ContactStats& _stats, const bool _recordStats)
	{
		const int _beginA = _grid.CellBegin(_cellA);
		const int _beginB = _grid.CellBegin(_cellB);
		const int _endA = _grid.CellEnd(_cellA);
		const int _endB = _grid.CellEnd(_cellB);
		if (_beginA == _endA || _beginB == _endB)
		{
			return;
		}
		for (int _a = _beginA; _a < _endA; ++_a)
		{
			const int _indexA = _grid.ItemAt(_a);
			for (int _b = _beginB; _b < _endB; ++_b)
			{
				const int _indexB = _grid.ItemAt(_b);
				ResolvePair(_particles[_indexA], _particles[_indexB], _params, _stats, _recordStats);
			}
		}
	}

	inline void ResolveBand(vector<Particle>& _particles, const UniformGrid& _grid, const int _bandBeginRow, const int _bandEndRow,
		const CollisionParams& _params, ContactStats& _stats, const bool _recordStats)
	{
		static constexpr int Offsets[4][2] = { { 0, 1 }, { 1, -1 }, { 1, 0 }, { 1, 1 } };
		const int _columns = _grid.GetColumnCount();
		for (int _y = _bandBeginRow; _y < _bandEndRow; ++_y)
		{
			for (int _x = 0; _x < _columns; ++_x)
			{
				const int _cell = _grid.CellAt(_x, _y);
				if (_grid.CellBegin(_cell) == _grid.CellEnd(_cell))
				{
					continue;
				}
				ResolveSameCell(_particles, _grid, _cell, _params, _stats, _recordStats);

				for (const auto& _offset : Offsets)
				{
					const int _nx = _x + _offset[0];
					const int _ny = _y + _offset[1];
					if (_nx < 0 || _nx >= _columns || _ny < _bandBeginRow || _ny >= _bandEndRow)
					{
						continue;
					}
					ResolveTwoCells(_particles, _grid, _cell, _grid.CellAt(_nx, _ny), _params, _stats, _recordStats);
				}
			}
		}
	}

	inline void ResolveBandBoundary(vector<Particle>& _particles, const UniformGrid& _grid, const int _rowA,
		const CollisionParams& _params, ContactStats& _stats, const bool _recordStats)
	{
		const int _columns = _grid.GetColumnCount();
		const int _rowB = _rowA + 1;
		for (int _x = 0; _x < _columns; ++_x)
		{
			const int _cellA = _grid.CellAt(_x, _rowA);
			if (_grid.CellBegin(_cellA) == _grid.CellEnd(_cellA))
			{
				continue;
			}
			if (_x > 0)
			{
				ResolveTwoCells(_particles, _grid, _cellA, _grid.CellAt(_x - 1, _rowB), _params, _stats, _recordStats);
			}
			ResolveTwoCells(_particles, _grid, _cellA, _grid.CellAt(_x, _rowB), _params, _stats, _recordStats);
			if (_x + 1 < _columns)
			{
				ResolveTwoCells(_particles, _grid, _cellA, _grid.CellAt(_x + 1, _rowB), _params, _stats, _recordStats);
			}
		}
	}
}

void ParticleSimulation::MonoSolveCollisions()
{
	if (particles.empty())
	{
		return;
	}

	const CollisionParams _params = MakeCollisionParams(settings);
	const int _rows = grid.GetRowCount();

	for (int _pass = 0; _pass < 2; ++_pass)
	{
		const bool _recordStats = _pass == 1;
		for (int _band = 0; _band < CollisionBandCount; ++_band)
		{
			const int _beginRow = (_band * _rows) / CollisionBandCount;
			const int _endRow = ((_band + 1) * _rows) / CollisionBandCount;
			ResolveBand(particles, grid, _beginRow, _endRow, _params, stats, _recordStats);
		}

		for (int _band = 1; _band < CollisionBandCount; ++_band)
		{
			const int _boundaryRow = (_band * _rows) / CollisionBandCount;
			if (_boundaryRow > 0 && _boundaryRow < _rows)
			{
				ResolveBandBoundary(particles, grid, _boundaryRow - 1, _params, stats, _recordStats);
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
	if (particles.empty())
	{
		return;
	}

	const CollisionParams _params = MakeCollisionParams(settings);
	const int _rows = grid.GetRowCount();

	for (int _pass = 0; _pass < 2; ++_pass)
	{
		const bool _recordStats = _pass == 1;
		pool->ParallelFor(
			CollisionBandCount,
			1,
			[&](int _band, int, int)
			{
				const int _beginRow = (_band * _rows) / CollisionBandCount;
				const int _endRow = ((_band + 1) * _rows) / CollisionBandCount;
				ResolveBand(particles, grid, _beginRow, _endRow, _params, stats, _recordStats);
			}
		);

		for (int _band = 1; _band < CollisionBandCount; ++_band)
		{
			const int _boundaryRow = (_band * _rows) / CollisionBandCount;
			if (_boundaryRow > 0 && _boundaryRow < _rows)
			{
				ResolveBandBoundary(particles, grid, _boundaryRow - 1, _params, stats, _recordStats);
			}
		}
	}

	for (Particle& _particle : particles)
	{
		KeepInWorld(_particle);
	}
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


void ParticleSimulation::SpawnConflictualPair()
{
	if (HasConflictualPair())
		return;

	const float _radius = settings.radius;
	const float _centerY = settings.worldHeight * 0.5f;
	const sf::Vector2f _leftPosition(settings.worldWidth * 0.35f, _centerY);
	const sf::Vector2f _rightPosition( settings.worldWidth * 0.65f, _centerY);

	Particle _left;
	_left.position = _leftPosition;
	_left.previousPosition = _leftPosition;
	_left.material = Material::Conflictual;

	Particle _right;
	_right.position = _rightPosition;
	_right.previousPosition = _rightPosition;
	_right.material = Material::Conflictual;

	const int _firstIndex = static_cast<int>(particles.size());

	particles.emplace_back(_left);
	particles.emplace_back(_right);

	conflictualIndices = {
		_firstIndex,
		_firstIndex + 1
	};
}


bool ParticleSimulation::AreConflictualTouching() const
{
	if (!HasConflictualPair())
		return false;

	const Particle& _first = particles[conflictualIndices.first];
	const Particle& _second = particles[conflictualIndices.second];
	const sf::Vector2f _delta = _first.position - _second.position;
	const float _distanceSquared = _delta.x * _delta.x + _delta.y * _delta.y;
	const float _contactDistance = settings.radius * 2.0f;
	return _distanceSquared <= _contactDistance * _contactDistance + 0.01f;
}


void ParticleSimulation::ApplyConflictualAttraction(float _deltaTime)
{
	if (!HasConflictualPair())
		return;

	Particle& _first = particles[conflictualIndices.first];
	Particle& _second = particles[conflictualIndices.second];

	const sf::Vector2f _direction = _second.position - _first.position;
	const float _distanceSquared = _direction.x * _direction.x + _direction.y * _direction.y;

	if (_distanceSquared <= 0.0001f)
		return;

	const float _distance = std::sqrt(_distanceSquared);
	const sf::Vector2f _normalizedDirection(_direction.x / _distance, _direction.y / _distance);
	constexpr float MAGNET_STRENGTH = 12000.f;
	constexpr float MAX_DISPLACEMENT = 8.f;
	const float _displacement = std::min(MAGNET_STRENGTH * _deltaTime * 0.5f, MAX_DISPLACEMENT);
	const sf::Vector2f _movement(_normalizedDirection.x * _displacement, _normalizedDirection.y * _displacement);

	_first.position += _movement;
	_first.previousPosition += _movement;
	_second.position -= _movement;
	_second.previousPosition -= _movement;
}

void ParticleSimulation::RemoveConflictualLoser(const bool _loserIsA)
{
	if (!HasConflictualPair())
		return;

	const int _loserIndex = _loserIsA ? conflictualIndices.first : conflictualIndices.second;

	if (_loserIndex < 0 || _loserIndex >= static_cast<int>(particles.size()))
	{
		return;
	}

	particles.erase(particles.begin() + _loserIndex);

	conflictualIndices = { -1, -1 };
}
