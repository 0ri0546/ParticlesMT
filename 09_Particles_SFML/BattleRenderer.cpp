
#include "BattleRenderer.h"

#include <algorithm>
#include <cmath>

BattleRenderer::BattleRenderer()
{
    fontLoaded = font.openFromFile("C:/Windows/Fonts/arial.ttf");
    if (duelBannerTexture.loadFromFile("assets/duel_banner.png"))
    {
        duelBannerSprite = std::make_unique<sf::Sprite>(duelBannerTexture);
    }
    if (BlueDuelistTexture.loadFromFile("assets/BlueParticle.png"))
    {
        BlueDuelistSprite = std::make_unique<sf::Sprite>(BlueDuelistTexture);
    }
    if (RedDuelistTexture.loadFromFile("assets/RedParticle.png"))
    {
        RedDuelistSprite = std::make_unique<sf::Sprite>(RedDuelistTexture);
    }
}

void BattleRenderer::Draw(
    sf::RenderWindow& _window,
    const BattleSystem& _battle
)
{
    const sf::Vector2u _windowSize = _window.getSize();

    const float _width = static_cast<float>(_windowSize.x);
    const float _height = static_cast<float>(_windowSize.y);

    const float _centerY = _height * 0.55f;

    const float _leftX = _width * 0.18f;
    const float _rightX = _width * 0.82f;

    constexpr float FIGHTER_RADIUS = 55.f;

    sf::RectangleShape _background({ _width, _height });
    _background.setFillColor(sf::Color(5, 10, 25, 175));
    _window.draw(_background);

    sf::Vector2f _positionA(_leftX, _centerY);
    sf::Vector2f _positionB(_rightX, _centerY);

    if (_battle.IsAttacking())
    {
        const float _progress = _battle.GetAttackProgress();

        const float _eased =
            _progress * _progress * (3.f - 2.f * _progress);

        const float _jumpHeight =
            std::sin(_progress * 3.14159265f) * 90.f;

        if (_battle.IsAttackerA())
        {
            _positionA.x += (_rightX - _leftX) * 0.55f * _eased;
            _positionA.y -= _jumpHeight;
        }
        else
        {
            _positionB.x -= (_rightX - _leftX) * 0.55f * _eased;
            _positionB.y -= _jumpHeight;
        }
    }

    constexpr float BAR_WIDTH = 220.f;
    constexpr float BAR_HEIGHT = 18.f;

    DrawHealthBar(
        _window,
        { _leftX - BAR_WIDTH * 0.5f, _centerY + 50.f },
        BAR_WIDTH,
        BAR_HEIGHT,
        _battle.GetHealthA(),
        _battle.GetMaxHealthA(),
        _battle.GetAttaqueDamageA(),
        sf::Color(50, 150, 255)
    );

    DrawHealthBar(
        _window,
        { _rightX - BAR_WIDTH * 0.5f, _centerY + 50.f},
        BAR_WIDTH,
        BAR_HEIGHT,
        _battle.GetHealthB(),
        _battle.GetMaxHealthB(),
        _battle.GetAttaqueDamageB(),
        sf::Color(255, 75, 75)
    );

    DrawFighter(
        _window,
        _positionA,
        FIGHTER_RADIUS,
        true
    );

    DrawFighter(
        _window,
        _positionB,
        FIGHTER_RADIUS,
        false
    );

    if (_battle.IsFinished())
    {
        DrawEndScreen(_window, _battle, _width, _height);
    }
}

void BattleRenderer::DrawEndScreen(
    sf::RenderWindow& _window,
    const BattleSystem& _battle,
    const float _width,
    const float _height
)
{
    sf::RectangleShape _panel({ 460.f, 230.f });

    _panel.setOrigin({ 230.f, 115.f });
    _panel.setPosition({ _width * 0.5f, _height * 0.5f });
    _panel.setFillColor(sf::Color(10, 15, 30, 245));
    _panel.setOutlineThickness(2.f);
    _panel.setOutlineColor(sf::Color(100, 150, 220));

    _window.draw(_panel);

    if (fontLoaded)
    {
        const std::string _winner =
            _battle.IsWinnerA()
            ? "PARTICULE BLEUE VICTORIEUSE"
            : "PARTICULE ROUGE VICTORIEUSE";

        sf::Text _title(font, "VICTOIRE !", 36);
        _title.setFillColor(sf::Color(255, 220, 100));

        sf::FloatRect _titleBounds = _title.getLocalBounds();

        _title.setOrigin({
            _titleBounds.position.x + _titleBounds.size.x * 0.5f,
            _titleBounds.position.y + _titleBounds.size.y * 0.5f
            });

        _title.setPosition({ _width * 0.5f, _height * 0.5f - 65.f });

        _window.draw(_title);

        sf::Text _winnerText(font, _winner, 18);
        _winnerText.setFillColor(sf::Color::White);

        sf::FloatRect _winnerBounds = _winnerText.getLocalBounds();

        _winnerText.setOrigin({
            _winnerBounds.position.x + _winnerBounds.size.x * 0.5f,
            _winnerBounds.position.y + _winnerBounds.size.y * 0.5f
            });

        _winnerText.setPosition({ _width * 0.5f, _height * 0.5f - 20.f });

        _window.draw(_winnerText);
    }

    const sf::FloatRect _buttonBounds =
        GetReturnButtonBounds(_width, _height);

    sf::RectangleShape _button(_buttonBounds.size);

    _button.setPosition(_buttonBounds.position);
    _button.setFillColor(sf::Color(35, 115, 190));
    _button.setOutlineThickness(2.f);
    _button.setOutlineColor(sf::Color(140, 200, 255));

    _window.draw(_button);

    if (fontLoaded)
    {
        sf::Text _buttonText(font, "Retour à la simulation", 20);
        _buttonText.setFillColor(sf::Color::White);

        const sf::FloatRect _textBounds = _buttonText.getLocalBounds();

        _buttonText.setOrigin({
            _textBounds.position.x + _textBounds.size.x * 0.5f,
            _textBounds.position.y + _textBounds.size.y * 0.5f
            });

        _buttonText.setPosition({
            _buttonBounds.position.x + _buttonBounds.size.x * 0.5f,
            _buttonBounds.position.y + _buttonBounds.size.y * 0.5f
            });

        _window.draw(_buttonText);
    }
}

sf::FloatRect BattleRenderer::GetReturnButtonBounds(
    const float _width,
    const float _height
) const
{
    constexpr sf::Vector2f BUTTON_SIZE(300.f, 55.f);

    return sf::FloatRect(
        {
            _width * 0.5f - BUTTON_SIZE.x * 0.5f,
            _height * 0.5f + 25.f
        },
        BUTTON_SIZE
    );
}

bool BattleRenderer::IsReturnButtonClicked(
    const sf::Vector2f _mousePosition,
    const sf::Vector2u _windowSize
) const
{
    const sf::FloatRect _bounds = GetReturnButtonBounds(
        static_cast<float>(_windowSize.x),
        static_cast<float>(_windowSize.y)
    );

    return _bounds.contains(_mousePosition);
}


void BattleRenderer::DrawFighter(
    sf::RenderWindow& _window,
    const sf::Vector2f _position,
    const float _radius,
    const bool _isBlue
)
{
    const float _size = _radius * 2.f;

    if (_isBlue)
    {
        BlueDuelistSprite->setScale({ 3, 3 });
        BlueDuelistSprite->setPosition({ _position });
        BlueDuelistSprite->setOrigin({ _radius, _radius });
    }
    else
    {
        RedDuelistSprite->setScale({ 3, 3 });
        RedDuelistSprite->setPosition({ _position });
        RedDuelistSprite->setOrigin({ _radius, _radius });
    }

    _window.draw(*BlueDuelistSprite);
    _window.draw(*RedDuelistSprite);
}

void BattleRenderer::DrawHealthBar(
    sf::RenderWindow& _window,
    const sf::Vector2f _position,
    const float _width,
    const float _height,
    const float _health,
    const float _maxHealth,
    const float _attaqueDamage,
    const sf::Color _color
)
{
    sf::RectangleShape _background({ _width, _height });

    _background.setPosition(_position);
    _background.setFillColor(sf::Color(35, 35, 45));
    _background.setOutlineThickness(2.f);
    _background.setOutlineColor(sf::Color::White);

    _window.draw(_background);

    const float _ratio = std::clamp(static_cast<float>(_health) / static_cast<float>(_maxHealth), 0.f, 1.f);

    sf::RectangleShape _fill({ _width * _ratio, _height });

    _fill.setPosition(_position);
    _fill.setFillColor(_color);

    std::ostringstream text; 
    text << std::fixed << std::setprecision(2) << _health << " / " << _maxHealth;

    sf::Text _title(font, text.str(), 32);
    _title.setFillColor(sf::Color(255, 220, 100));
    _title.setPosition({ _position.x, _position.y + 50.0f});

    std::ostringstream textAttaque;
    textAttaque << std::fixed << std::setprecision(2) << " Attaque : " << _attaqueDamage;

    sf::Text _titleAttaque(font, textAttaque.str(), 32);
    _titleAttaque.setFillColor(sf::Color(255, 220, 100));
    _titleAttaque.setPosition({ _position.x, _position.y + 90.0f });
    
    _window.draw(_fill);
    _window.draw(_title);
    _window.draw(_titleAttaque);
}

void BattleRenderer::DrawDuelBanner(sf::RenderWindow& _window)
{
    if (!duelBannerSprite)
        return;

    const sf::Vector2u _windowSize = _window.getSize();
    const sf::Vector2u _textureSize = duelBannerTexture.getSize();

    const float _width = static_cast<float>(_windowSize.x);
    const float _height = static_cast<float>(_windowSize.y);

    const float _targetWidth = _width * 0.55f;
    const float _scale = _targetWidth / static_cast<float>(_textureSize.x);

    duelBannerSprite->setScale({ _scale, _scale });

    const sf::FloatRect _bounds = duelBannerSprite->getGlobalBounds();

    duelBannerSprite->setPosition({(_width - _bounds.size.x) * 0.5f, (_height - _bounds.size.y) * 0.5f});

    _window.draw(*duelBannerSprite);
}
