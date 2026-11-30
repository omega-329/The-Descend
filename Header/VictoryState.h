#ifndef OOP_VICTORYSTATE_H
#define OOP_VICTORYSTATE_H

#include "GameState.h"
#include <SFML/Audio/Music.hpp>
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class Game;

// Shown when PlayingState runs out of monsters. It is the mirror of
// GameOverState: same "the run is over, stack gets cleared" idea, but the tone
// is green and the way out is back to the menu instead of a retry.
class VictoryState : public GameState
{
public:
    VictoryState(Game& game, std::vector<std::string> survivors);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;

private:
    void confirmSelection();

    Game& game;
    std::vector<std::string> survivors;

    sf::Text title;
    sf::Text subtitle;
    sf::Text returnText;
    sf::Text quitText;
    sf::Music victorySfx;

    int menuIndex = 0;
    float inputDelay = 0.4f;
};

#endif //OOP_VICTORYSTATE_H
