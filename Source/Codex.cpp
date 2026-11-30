#include "../Header/Codex.h"
#include "../Header/EntityLoader.h"
#include "../Header/ItemLoader.h"
#include "../Header/Weapon.h"
#include "../Header/Armor.h"
#include "../Header/Flask.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <set>
#include <utility>

void Codex::load(const std::string& entitiesFile,
                 const std::string& itemsFile,
                 const std::string& spriteDir,
                 const std::string& unlockFile)
{
    auto all = loadEntities(entitiesFile);

    // entities.txt layout: first kHunterCount entries are playable hunters,
    // everything after them is a monster. Same split PlayingState uses.
    const std::size_t hunters = std::min(kHunterCount, all.size());

    m_characters.assign(all.begin(), all.begin() + static_cast<std::ptrdiff_t>(hunters));
    m_monsters.assign(all.begin() + static_cast<std::ptrdiff_t>(hunters), all.end());

    m_weapons.clear();
    m_armors.clear();
    m_consumables.clear();

    std::set<std::string> usedItemNames;
    auto addItem = [&](const Item* item, ItemEntry::Kind kind)
    {
        if (!item || !usedItemNames.insert(item->getName()).second)
            return;

        ItemEntry entry;
        entry.kind = kind;
        entry.name = item->getName();
        entry.description = item->getDescription();

        if (const auto* weapon = dynamic_cast<const ::weapons*>(item))
        {
            entry.damage = weapon->getDamage();
            entry.miss = weapon->getMiss();
        }
        else if (const auto* armorPiece = dynamic_cast<const armor*>(item))
        {
            entry.reduction = armorPiece->getDamageReduction();
        }
        else if (const auto* flask = dynamic_cast<const flasks*>(item))
        {
            entry.damage = flask->getDamage();
            entry.healing = flask->getHealing();
            entry.armorBonus = flask->getArmorBonus();
        }

        switch (kind)
        {
            case ItemEntry::Kind::Weapon:    m_weapons.push_back(entry); break;
            case ItemEntry::Kind::Armor:     m_armors.push_back(entry); break;
            case ItemEntry::Kind::Consumable: m_consumables.push_back(entry); break;
        }
    };

    for (const auto& item : loadItemsFromFile(itemsFile))
    {
        if (dynamic_cast<::weapons*>(item.get()))
            addItem(item.get(), ItemEntry::Kind::Weapon);
        else if (dynamic_cast<armor*>(item.get()))
            addItem(item.get(), ItemEntry::Kind::Armor);
        else if (dynamic_cast<flasks*>(item.get()))
            addItem(item.get(), ItemEntry::Kind::Consumable);
    }

    m_unlockFile = unlockFile;

    if (!m_fallback.loadFromFile(spriteDir + "enemy.png"))
        std::cerr << "Codex: missing fallback texture enemy.png" << std::endl;

    if (!m_hunterFallback.loadFromFile(spriteDir + "hunter.png"))
        std::cerr << "Codex: missing fallback texture hunter.png" << std::endl;

    auto loadTexture = [&](const std::string& name, const sf::Texture& fallback)
    {
        sf::Texture tex;

        if (tex.loadFromFile(spriteDir + name + ".png"))
        {
            // Most entities have no art yet, so only the ones that do get
            // their own texture; the rest share the fallback.
            auto inserted = m_owned.emplace(name, std::move(tex));
            m_textures[name] = &inserted.first->second;
        }
        else
        {
            m_textures[name] = &fallback;
        }
    };

    for (const auto& character : m_characters)
        loadTexture(character.getName(), m_hunterFallback);

    for (const auto& monster : m_monsters)
        loadTexture(monster.getName(), m_fallback);

    loadUnlocks();
}

Entity* Codex::findEntity(const std::string& name)
{
    for (Entity& character : m_characters)
        if (character.getName() == name)
            return &character;

    for (Entity& monster : m_monsters)
        if (monster.getName() == name)
            return &monster;

    return nullptr;
}

const Entity* Codex::findEntity(const std::string& name) const
{
    for (const Entity& character : m_characters)
        if (character.getName() == name)
            return &character;

    for (const Entity& monster : m_monsters)
        if (monster.getName() == name)
            return &monster;

    return nullptr;
}

ItemEntry* Codex::findItem(const std::string& name)
{
    for (ItemEntry& item : m_weapons)
        if (item.name == name) return &item;
    for (ItemEntry& item : m_armors)
        if (item.name == name) return &item;
    for (ItemEntry& item : m_consumables)
        if (item.name == name) return &item;
    return nullptr;
}

const ItemEntry* Codex::findItem(const std::string& name) const
{
    for (const ItemEntry& item : m_weapons)
        if (item.name == name) return &item;
    for (const ItemEntry& item : m_armors)
        if (item.name == name) return &item;
    for (const ItemEntry& item : m_consumables)
        if (item.name == name) return &item;
    return nullptr;
}

void Codex::markSeen(const std::string& name)
{
    Entity* entity = findEntity(name);
    if (!entity || entity->isUnlocked())
        return;

    entity->Unlock();
    saveUnlocks();
}

bool Codex::isSeen(const std::string& name) const
{
    const Entity* entity = findEntity(name);
    return entity != nullptr && entity->isUnlocked();
}

void Codex::markItemSeen(const std::string& name)
{
    ItemEntry* item = findItem(name);
    if (!item || item->unlocked)
        return;

    item->unlocked = true;
    saveUnlocks();
}

bool Codex::isItemSeen(const std::string& name) const
{
    const ItemEntry* item = findItem(name);
    return item != nullptr && item->unlocked;
}

void Codex::loadUnlocks()
{
    if (m_unlockFile.empty())
        return;

    std::ifstream in(m_unlockFile);
    if (!in)
        return;                       // first run: no save file yet

    std::string line;
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')   // Windows CRLF
            line.pop_back();

        if (line.empty())
            continue;

        // Older save files stored bare entity names. Items use a prefix so
        // an item can never be mistaken for a monster with the same name.
        if (line.rfind("item:", 0) == 0)
        {
            if (ItemEntry* item = findItem(line.substr(5)))
                item->unlocked = true;
        }
        else if (Entity* entity = findEntity(line))
        {
            entity->Unlock();
        }
    }
}

void Codex::saveUnlocks() const
{
    if (m_unlockFile.empty())
        return;

    std::ofstream out(m_unlockFile, std::ios::trunc);
    if (!out)
    {
        std::cerr << "Codex: cannot write " << m_unlockFile << std::endl;
        return;
    }

    for (const Entity& character : m_characters)
        if (character.isUnlocked())
            out << character.getName() << '\n';

    for (const Entity& monster : m_monsters)
        if (monster.isUnlocked())
            out << monster.getName() << '\n';

    for (const ItemEntry& item : m_weapons)
        if (item.unlocked)
            out << "item:" << item.name << '\n';
    for (const ItemEntry& item : m_armors)
        if (item.unlocked)
            out << "item:" << item.name << '\n';
    for (const ItemEntry& item : m_consumables)
        if (item.unlocked)
            out << "item:" << item.name << '\n';
}

const sf::Texture& Codex::textureFor(const std::string& name) const
{
    auto it = m_textures.find(name);
    return (it != m_textures.end()) ? *it->second : m_fallback;
}
