//
// Created by omega on 05.01.2026.
//

#ifndef OOP_INVENTORYSTATE_H
#define OOP_INVENTORYSTATE_H
#pragma once
#include "GameState.h"
#include "PlayerInventory.h"
#include "Player.h"
#include <string>
#include <vector>

class Game;

enum class MenuLayer {
    LAYER_CHARACTERS,
    LAYER_ACTIONS,
    LAYER_ITEMS
};

class InventoryState : public GameState
{
public:
    InventoryState(Game& game, Player& player, sf::Font& font);

    void handleEvent(const sf::Event& event) override;
    void update(float) override {}
    void draw(sf::RenderWindow& window) override;

private:
    Game& game;
    Player& player;
    sf::Font& font;

    MenuLayer currentLayer = MenuLayer::LAYER_CHARACTERS;

    int selectedCharIndex = 0;
    int selectedActionIndex = 0;
    int selectedItemIndex = 0;

    std::string statusMessage;

    std::vector<Item*> getFilteredItems() const;

    // Bottom-left strip showing every limb of the selected hunter.
    void drawLimbStatus(sf::RenderWindow& window);

    // Which hunter is currently carrying this item, or nullptr if it is free.
    Character* holderOf(Item* item) const;

    void equipOrUseItem(Item* item);
};
#endif //OOP_INVENTORYSTATE_H