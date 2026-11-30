//
// Created by omega on 04.01.2026.
//

#ifndef OOP_GAME_H
#define OOP_GAME_H
#pragma once
#include <deque>
#include <functional>
#include <memory>
#include "GameState.h"
#include "Weapon.h"
#include "PlayerInventory.h"
#include "Codex.h"
#include "UiSounds.h"

class Game
{
public:
    Game();
    void run();
    void changeState(std::unique_ptr<GameState> newState);
    sf::Font& getFont();
    sf::Texture& getPlayerTexture();
    Codex& getCodex();
    UiSounds& getUiSounds();
    void pushState(std::unique_ptr<GameState> newState);
    void popState();
    void applyPendingStateChanges();
    void quit();

    // Fade the screen to black over `duration`, run `onBlack` at full black,
    // then fade back in over the same duration. Input is blocked while fading.
    void fadeThroughBlack(float duration, std::function<void()> onBlack);
    [[nodiscard]] bool isFading() const;

private:
    enum class FadePhase { None, Out, In };

    void updateFade(float dt);
    void drawFade(sf::RenderWindow& window);

    sf::RenderWindow window;
    sf::Clock clock;
    // State mutations are queued and applied only at safe points in run(),
    // never from inside a state's own event handler or update().
    struct PendingStateOp {
        virtual ~PendingStateOp() = default;
        virtual void apply(Game& game) = 0;
    };
    struct ChangeStateOp final : PendingStateOp {
        std::unique_ptr<GameState> next;
        explicit ChangeStateOp(std::unique_ptr<GameState> n);
        void apply(Game& game) override;
    };
    struct PushStateOp final : PendingStateOp {
        std::unique_ptr<GameState> next;
        explicit PushStateOp(std::unique_ptr<GameState> n);
        void apply(Game& game) override;
    };
    struct PopStateOp final : PendingStateOp {
        void apply(Game& game) override;
    };

    std::vector<std::unique_ptr<GameState>> state;
    std::deque<std::unique_ptr<PendingStateOp>> pendingStateOps;
    sf::Texture playerTexture;
    sf::Font font;
    UiSounds uiSounds;
    Codex codex;

    FadePhase fadePhase = FadePhase::None;
    float fadeDuration = 0.f;
    float fadeTimer = 0.f;
    std::function<void()> fadeAction;
    sf::RectangleShape fadeRect;
};
#endif //OOP_GAME_H