#pragma once

#include "ParticleSimulation.h"

class BlackHoleSystem {
public:
	BlackHoleSystem(std::vector<Particle>&);
	bool Update(sf::RenderWindow&, float, float);
	int GetIngested() const { return m_ingestedParticles; }

private:
	std::vector<Particle>& particles;
	int m_ingestedParticles = 0;
};
