
#pragma once

#include <memory>

#include <SFML/Graphics.hpp>

#include "BattleSystem.h"

class BattleRenderer
{
public:
    BattleRenderer();

    void Draw(
        sf::RenderWindow& _window,
        const BattleSystem& _battle
    );

    bool IsReturnButtonClicked(
        sf::Vector2f _mousePosition,
        sf::Vector2u _windowSize
    ) const;

    void DrawDuelBanner(sf::RenderWindow& _window);

private:
    void DrawFighter(
        sf::RenderWindow& _window,
        sf::Vector2f _position,
        float _radius,
        sf::Color _color,
        bool _isAttacking
    );

    void DrawHealthBar(
        sf::RenderWindow& _window,
        sf::Vector2f _position,
        float _width,
        float _height,
        int _health,
        int _maxHealth,
        sf::Color _color
    );

    void DrawEndScreen(
        sf::RenderWindow& _window,
        const BattleSystem& _battle,
        float _width,
        float _height
    );

    sf::FloatRect GetReturnButtonBounds(
        float _width,
        float _height
    ) const;

    sf::Font font;
    bool fontLoaded = false;

    sf::Texture duelBannerTexture;
    std::unique_ptr<sf::Sprite> duelBannerSprite;
};
