#pragma once

#include <SFML/Graphics.hpp>

#include "ParticleSimulation.h"

class BlackHoleRenderer {
public:
	BlackHoleRenderer(const SimulationSettings&);
	void Update(sf::RenderWindow&, int);
	void Draw(sf::RenderWindow&);
	float GetRadius() { return m_textures[0].getRadius() * m_textures[0].getScale().x; }

private:
	std::array<sf::CircleShape, 1> m_textures;
};
