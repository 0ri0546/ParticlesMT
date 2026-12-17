#include "BlackHoleRenderer.h"

BlackHoleRenderer::BlackHoleRenderer(const SimulationSettings& _settings)
{
	for (size_t i = 0; i < m_textures.size(); ++i)
	{
		auto& _circle = m_textures[i];
		_circle = sf::CircleShape(_settings.worldHeight / 20.0f - i * 6.0f, 100);
		if (i % 2 == 0) _circle.setFillColor(sf::Color::Black);
		else _circle.setFillColor(sf::Color::Yellow);
		_circle.setOutlineColor(sf::Color::White);
		_circle.setOutlineThickness(3.0f);
		_circle.setOrigin(_circle.getLocalBounds().size / 2.0f);
	}
}

void BlackHoleRenderer::Update(sf::RenderWindow& _window, int _ingested)
{
	static constexpr int SIM_MAX = 40'000;
	for (auto& _circle : m_textures)
	{
		_circle.setScale({
			1.0f + static_cast<float>(static_cast<float>(_ingested) / SIM_MAX) * 5.0f,
			1.0f + static_cast<float>(static_cast<float>(_ingested) / SIM_MAX) * 5.0f
		});
		_circle.setPosition(sf::Vector2f(sf::Mouse::getPosition(_window)));
	}
}

void BlackHoleRenderer::Draw(sf::RenderWindow& _window)
{
	for (auto& _texture : m_textures)
	{
		_window.draw(_texture);
	}
}
