#ifndef OOP_CREDITSSTATE_H
#define OOP_CREDITSSTATE_H
#pragma once

#include "GameState.h"
#include <string>
#include <vector>

class Game;

// Read-only scrollable overlay for Data_folder/credits.txt. It sits on top of
// MainMenuState, so the menu music keeps playing while it is open.
class CreditsState : public GameState
{
public:
    explicit CreditsState(Game& game);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;

private:
    [[nodiscard]] int maxScroll() const;

    Game& game;
    sf::Text title;
    sf::Text body;
    sf::Text hint;

    std::vector<std::string> lines;
    int scroll = 0;
};

#endif //OOP_CREDITSSTATE_H
