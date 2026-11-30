#ifndef OOP_CODEX_H
#define OOP_CODEX_H
#pragma once

#include <map>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "Entity.h"

// A catalogue row for an item. Items have no art, so CodexState merges the
// portrait and description columns when one of these is selected.
struct ItemEntry
{
    enum class Kind { Weapon, Armor, Consumable };

    Kind kind = Kind::Weapon;
    std::string name;
    std::string description;
    float damage = 0.f;      // weapon damage / flask damage
    float miss = 0.f;        // weapons only
    float reduction = 0.f;   // armor only, percent
    float healing = 0.f;     // flasks only
    float armorBonus = 0.f;  // flasks only
    bool unlocked = false;
};

// Persistent catalogue of everything the player can look up.
// It owns the entity data, item records and one texture per entity, and it
// lives in Game, so it outlives every state (menu, combat, game over...).
//
// The "seen" flag lives on Entity::unlocked / ItemEntry::unlocked, and every
// unlock is persisted to a small text file so the codex survives closing the game.
class Codex
{
public:
    void load(const std::string& entitiesFile,
              const std::string& itemsFile,
              const std::string& spriteDir,
              const std::string& unlockFile);

    [[nodiscard]] const std::vector<Entity>& characters() const { return m_characters; }
    [[nodiscard]] const std::vector<Entity>& monsters() const { return m_monsters; }
    [[nodiscard]] const std::vector<ItemEntry>& weapons() const { return m_weapons; }
    [[nodiscard]] const std::vector<ItemEntry>& armors() const { return m_armors; }
    [[nodiscard]] const std::vector<ItemEntry>& consumables() const { return m_consumables; }

    // Unlocks the entity (monster or hunter) with this name and writes the save file.
    void markSeen(const std::string& name);
    [[nodiscard]] bool isSeen(const std::string& name) const;

    // Items are unlocked when they first enter the inventory.
    void markItemSeen(const std::string& name);
    [[nodiscard]] bool isItemSeen(const std::string& name) const;

    // Never returns an invalid reference: if the file is missing we fall back
    // to a generic texture (or an empty one, which the caller must not draw).
    const sf::Texture& textureFor(const std::string& name) const;

private:
    Entity* findEntity(const std::string& name);
    const Entity* findEntity(const std::string& name) const;
    ItemEntry* findItem(const std::string& name);
    const ItemEntry* findItem(const std::string& name) const;

    void loadUnlocks();
    void saveUnlocks() const;

    std::vector<Entity> m_characters;
    std::vector<Entity> m_monsters;
    std::vector<ItemEntry> m_weapons;
    std::vector<ItemEntry> m_armors;
    std::vector<ItemEntry> m_consumables;

    // Only entities that actually have a PNG get their own texture; everyone
    // else shares a fallback. With 40+ entities that is far fewer GPU uploads
    // than one copy per name. std::map keeps nodes stable, so the pointers in
    // m_textures stay valid.
    std::map<std::string, sf::Texture> m_owned;
    std::map<std::string, const sf::Texture*> m_textures;
    sf::Texture m_fallback;         // monsters without art -> enemy.png
    sf::Texture m_hunterFallback;   // hunters without art -> hunter.png

    std::string m_unlockFile;
};

#endif //OOP_CODEX_H
