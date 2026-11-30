#ifndef OOP_CODEXSTATE_H
#define OOP_CODEXSTATE_H
#pragma once

#include "GameState.h"
#include "Codex.h"
#include <array>
#include <cstddef>
#include <string>
#include <vector>

class Game;

enum class CodexCategory { Monsters, Characters, Weapons, Armors, Consumables, Count };

// Three equal columns for creatures:
//   1. the list of categories + entries
//   2. the selected entity's portrait
//   3. top = description, bottom = limb stats, paginated like a book
//
// Items have no art, so when one is selected columns 2 and 3 become a single
// wide panel (description above, stats below).
//
// Everything starts locked: name shows as "???", no portrait, no description
// and no stats. Monsters unlock when a fight begins, hunters unlock when they
// join your party, and items unlock when they first enter your inventory.
class CodexState : public GameState
{
public:
    explicit CodexState(Game& game);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderWindow& window) override;

private:
    struct Entry
    {
        const Entity* entity = nullptr;
        const ItemEntry* item = nullptr;
        CodexCategory category = CodexCategory::Monsters;
    };

    // One line per row in the left column: a section header or an entry.
    struct Line
    {
        std::string text;
        bool header = false;
        int entry = -1;
        CodexCategory category = CodexCategory::Monsters;
    };

    void rebuildLines();
    void moveSelection(int delta);
    void ensureSelectionVisible();
    [[nodiscard]] bool isLocked(int index) const;
    [[nodiscard]] bool currentIsItem() const;

    // Creature stats are split into fixed-size pages, one page per Left/Right.
    [[nodiscard]] int pageCount() const;
    [[nodiscard]] int lastPage() const;

    void drawList(sf::RenderWindow& window, sf::Font& font) const;
    void drawPortrait(sf::RenderWindow& window, sf::Font& font) const;
    void drawDescription(sf::RenderWindow& window, sf::Font& font, float x) const;
    void drawStats(sf::RenderWindow& window, sf::Font& font, float x) const;
    void drawItemStats(sf::RenderWindow& window, sf::Font& font,
                       const ItemEntry& item, float x) const;

    Game& game;
    const std::vector<Entity>& monsters;
    const std::vector<Entity>& characters;
    const std::vector<ItemEntry>& weapons;
    const std::vector<ItemEntry>& armors;
    const std::vector<ItemEntry>& consumables;

    std::vector<Entry> entries;
    std::vector<std::string> wrappedDescriptions;

    std::vector<Line> lines;
    int listOffset = 0;

    std::array<bool, static_cast<std::size_t>(CodexCategory::Count)> collapsed{};
    int selectedLine = -1;
    int selectedEntry = -1;
    int statsPage = 0;

    sf::Text title;
    sf::Text hint;
};

#endif //OOP_CODEXSTATE_H
