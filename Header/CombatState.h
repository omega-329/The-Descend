

#ifndef OOP_COMBATSTATE_H
#define OOP_COMBATSTATE_H
#include "GameState.h"
#include "Combat.h"
#include "Player.h"
#include <SFML/Audio/Music.hpp>
#include <random>
#include <vector>
#include <string>

class Game;

enum class SubState {
    SelectingAction,
    SelectingLimb,
    SelectingItem
};

class CombatState : public GameState
{
public:
    CombatState(Game& game, Player& player, Enemies enemy, const sf::Texture& enemyTex);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;

private:
    Game& game;
    Player& playerRef;

    Combat combatSystem;

    sf::Music enemyBattleMusic;
    sf::Music enemyDefeatSfx;

    SubState subState = SubState::SelectingAction;
    const std::vector<std::string> actionOptions{"Attack", "Guard", "Item"};
    int menuIndex = 0;
    int limbIndex = 0;
    int itemIndex = 0;

    // Limb targeting skips severed limbs entirely.
    int firstIntactLimb();
    int stepToIntactLimb(int from, int dir);

    // Roll and add the defeated enemy's loot to the shared inventory.
    void grantDrops();

    sf::RectangleShape uiBox;
    float enemyTurnTimer = 0.0f;

    float endBattleTimer = 0.0f;

    // How long the VICTORY + Loot screen stays up: the defeat sting's full
    // duration plus 2 seconds. Set in the constructor from the loaded MP3.
    float lootScreenDuration = 8.0f;

    bool battleOver = false;

    std::mt19937 rng{std::random_device{}()};
    bool dropsGranted = false;
    std::string lootMessage;

    int scrollOffset = 0;
    const int VISIBLE_ITEMS = 5;
};
#endif //OOP_COMBATSTATE_H