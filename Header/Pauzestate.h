#ifndef OOP_PAUZESTATE_H
#define OOP_PAUZESTATE_H
#pragma once

#include "GameState.h"
#include <SFML/Audio/Music.hpp>

class Game;

// Pause overlay used both while roaming and during combat. The music reference
// belongs to the state underneath, so it can be paused here and resumed when
// the player chooses Resume.
class PauseMenuState : public GameState
{
public:
    PauseMenuState(Game& game, sf::Font& font, sf::Music& pausedMusic);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;

private:
    void confirmSelection();

    Game& game;
    sf::Music& pausedMusic;

    sf::Text title;
    sf::Text resumeText;
    sf::Text restrategizeText;
    sf::Text resignText;

    int menuIndex = 0;
};

#endif //OOP_PAUZESTATE_H
