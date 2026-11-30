
#include "../Header/Game.h"
#include "../Header/GameState.h"
#include "../Header/PlayState.h"
#include "../Header/ItemLoader.h"
#include "../Header/MainMenuState.h"
#include <SFML/Graphics/Font.hpp>
#include <algorithm>
#include <cstdint>
Game::Game()
    : window(sf::VideoMode({1200, 800}), "The Descent")
{
    if (!playerTexture.loadFromFile("../Sprite/Player.png"))
        throw std::runtime_error("Failed to load texture");

    if (!font.openFromFile("../Random Assets/OldLondon.ttf"))
        throw std::runtime_error("Failed to load font");
    codex.load("../Data_folder/entities.txt",
               "../Data_folder/thebusiness.txt",
               "../Sprite/",
               "../Data_folder/codex.txt");

    fadeRect.setSize({1200.f, 800.f});
    fadeRect.setFillColor(sf::Color::Black);

    state.push_back(std::make_unique<MainMenuState>(*this));
}

void Game::run()
{
    while (window.isOpen())
    {
        while (auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
            // While the screen is fading, swallow input so the player cannot
            // move or open menus mid-transition.
            if (!state.empty() && !isFading()) {
                state.back()->handleEvent(*event);
                applyPendingStateChanges();   // safe point after the handler returns
            }
        }

        float dt = clock.restart().asSeconds();
        updateFade(dt);
        applyPendingStateChanges();           // fade actions may queue a swap
        if (!state.empty()) {
            state.back()->update(dt);
            applyPendingStateChanges();       // update may queue a swap
        }
        window.clear();
        if (!state.empty()) {
            state.back()->draw(window);
        }
        drawFade(window);
        window.display();
    }
}

Game::ChangeStateOp::ChangeStateOp(std::unique_ptr<GameState> n)
    : next(std::move(n)) {}

void Game::ChangeStateOp::apply(Game& game)
{
    // Pop top-first: overlays die before the states they depend on.
    while (!game.state.empty())
        game.state.pop_back();
    game.state.push_back(std::move(next));
}

void Game::changeState(std::unique_ptr<GameState> newState)
{
    pendingStateOps.push_back(
        std::make_unique<ChangeStateOp>(std::move(newState)));
}

sf::Font& Game::getFont()
{
    return font;
}
sf::Texture& Game::getPlayerTexture()
{
    return playerTexture;
}
Codex& Game::getCodex()
{
    return codex;
}
UiSounds& Game::getUiSounds()
{
    return uiSounds;
}
Game::PushStateOp::PushStateOp(std::unique_ptr<GameState> n)
    : next(std::move(n)) {}

void Game::PushStateOp::apply(Game& game)
{
    game.state.push_back(std::move(next));
}

void Game::PopStateOp::apply(Game& game)
{
    if (!game.state.empty())
        game.state.pop_back();
}

void Game::pushState(std::unique_ptr<GameState> newState) {
    pendingStateOps.push_back(
        std::make_unique<PushStateOp>(std::move(newState)));
}

void Game::popState() {
    pendingStateOps.push_back(std::make_unique<PopStateOp>());
}

void Game::applyPendingStateChanges()
{
    while (!pendingStateOps.empty())
    {
        auto op = std::move(pendingStateOps.front());
        pendingStateOps.pop_front();
        op->apply(*this);
    }
}
void Game::quit() { window.close(); }

void Game::fadeThroughBlack(float duration, std::function<void()> onBlack)
{
    fadePhase = FadePhase::Out;
    fadeDuration = duration;
    fadeTimer = 0.f;
    fadeAction = std::move(onBlack);
    fadeRect.setFillColor(sf::Color(0, 0, 0, 0));
}

bool Game::isFading() const { return fadePhase != FadePhase::None; }

void Game::updateFade(float dt)
{
    if (fadePhase == FadePhase::None) return;

    fadeTimer += dt;
    const float t = fadeDuration > 0.f ? std::clamp(fadeTimer / fadeDuration, 0.f, 1.f) : 1.f;

    if (fadePhase == FadePhase::Out)
    {
        fadeRect.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(t * 255.f)));
        if (t >= 1.f)
        {
            if (fadeAction) fadeAction();          // state swap happens on full black
            fadeAction = nullptr;
            fadePhase = FadePhase::In;
            fadeTimer = 0.f;
        }
    }
    else
    {
        fadeRect.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>((1.f - t) * 255.f)));
        if (t >= 1.f)
            fadePhase = FadePhase::None;
    }
}

void Game::drawFade(sf::RenderWindow& window)
{
    if (fadePhase != FadePhase::None)
        window.draw(fadeRect);
}
