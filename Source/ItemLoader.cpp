#include "../Header/ItemFactory.h"
#include "../Header/ItemLoader.h"
#include "../Header/Weapon.h"
#include "../Header/Armor.h"
#include "../Header/Flask.h"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <set>

namespace {

struct Pools
{
    std::vector<std::unique_ptr<Item>> weapons, armors, healing, damage, armorBuff;
};

// Reads the data file once and sorts its rows into the five kinds of item.
// Duplicated names are dropped: every item in a pool is a distinct item.
Pools loadPools(const std::string& path)
{
    Pools pools;
    auto all = loadItemsFromFile(path);
    std::set<std::string> usedNames;

    for (auto& item : all)
    {
        if (!item) continue;
        if (!usedNames.insert(item->getName()).second) continue;

        if (dynamic_cast<weapons*>(item.get()))
            pools.weapons.push_back(std::move(item));
        else if (dynamic_cast<armor*>(item.get()))
            pools.armors.push_back(std::move(item));
        else if (auto* f = dynamic_cast<flasks*>(item.get()))
        {
            // Flask columns in thebusiness.txt are: dmg, heal, armor.
            if (f->getHealing() != 0.f)
                pools.healing.push_back(std::move(item));
            else if (f->getDamage() != 0.f)
                pools.damage.push_back(std::move(item));
            else if (f->getArmorBonus() != 0.f)
                pools.armorBuff.push_back(std::move(item));
        }
    }
    return pools;
}

// Moves one random item out of a pool.
std::unique_ptr<Item> takeRandom(std::vector<std::unique_ptr<Item>>& pool, std::mt19937& rng)
{
    if (pool.empty()) return nullptr;

    std::uniform_int_distribution<std::size_t> dist(0, pool.size() - 1);
    const auto pos = pool.begin() + static_cast<std::ptrdiff_t>(dist(rng));
    auto item = std::move(*pos);
    pool.erase(pos);
    return item;
}

// Healing flasks may repeat in a drop (there are only two kinds), so make a
// fresh instance instead of moving the one out of the pool.
std::unique_ptr<Item> cloneHealingFlask(const std::vector<std::unique_ptr<Item>>& healing,
                                        std::mt19937& rng)
{
    if (healing.empty()) return nullptr;

    std::uniform_int_distribution<std::size_t> dist(0, healing.size() - 1);
    const auto* f = static_cast<const flasks*>(healing[dist(rng)].get());

    return std::make_unique<flasks>(f->getDamage(), f->getHealing(), f->getArmorBonus(),
                                    f->getName(), f->getDescription());
}

} // namespace

std::vector<std::unique_ptr<Item>> loadItemsFromFile(const std::string& path)
{
    std::vector<std::unique_ptr<Item>> items;
    std::ifstream file(path);

    std::string line;
    while (std::getline(file, line))
    {
        // Blank separator rows are not items; ItemFactory would throw on them.
        if (line.find_first_not_of(" \t\r\n") == std::string::npos)
            continue;

        std::stringstream ss(line);
        std::string type;
        std::getline(ss, type, ',');

        std::vector<std::string> data;
        std::string token;
        while (std::getline(ss, token, ','))
            data.push_back(token);

        items.push_back(ItemFactory::create(type, data));
    }

    return items;
}

std::vector<std::unique_ptr<Item>> loadStartingItems(const std::string& path, std::mt19937& rng)
{
    Pools pools = loadPools(path);
    std::vector<std::unique_ptr<Item>> result;

    auto take = [&](std::vector<std::unique_ptr<Item>>& pool, std::size_t count)
    {
        std::shuffle(pool.begin(), pool.end(), rng);
        for (std::size_t i = 0; i < count && i < pool.size(); ++i)
            result.push_back(std::move(pool[i]));
    };

    take(pools.weapons, 4);
    take(pools.armors, 4);

    // Exactly one of each consumable kind, picked at random from its pool.
    take(pools.healing, 1);
    take(pools.damage, 1);
    take(pools.armorBuff, 1);

    // If a category ever runs dry, top up with other flasks so a run still
    // starts with three distinct consumables.
    std::size_t flaskCount = 0;
    for (const auto& item : result)
        if (dynamic_cast<flasks*>(item.get()))
            ++flaskCount;

    if (flaskCount < 3)
    {
        std::vector<std::unique_ptr<Item>> spare;
        for (auto* pool : {&pools.healing, &pools.damage, &pools.armorBuff})
            for (auto& item : *pool)
                if (item)
                    spare.push_back(std::move(item));
        take(spare, 3 - flaskCount);
    }

    return result;
}

std::vector<std::unique_ptr<Item>> loadDropItems(const std::string& path, std::mt19937& rng)
{
    Pools pools = loadPools(path);
    std::vector<std::unique_ptr<Item>> drops;

    // Coin flip: a weapon or a piece of armor, then one at random from it.
    std::bernoulli_distribution weaponOrArmor(0.5);
    auto equipment = weaponOrArmor(rng)
        ? takeRandom(pools.weapons, rng)
        : takeRandom(pools.armors, rng);
    if (equipment)
        drops.push_back(std::move(equipment));

    // Three healing flasks. Repeats are fine: they stack in the inventory.
    for (int i = 0; i < 3; ++i)
        if (auto flask = cloneHealingFlask(pools.healing, rng))
            drops.push_back(std::move(flask));

    // One or two armor buffs / bombs, chosen from their combined pool.
    std::vector<std::unique_ptr<Item>> bombsAndArmor;
    for (auto* pool : {&pools.damage, &pools.armorBuff})
        for (auto& item : *pool)
            if (item)
                bombsAndArmor.push_back(std::move(item));

    std::uniform_int_distribution<int> oneOrTwo(1, 2);
    const int extra = oneOrTwo(rng);
    for (int i = 0; i < extra; ++i)
        if (auto item = takeRandom(bombsAndArmor, rng))
            drops.push_back(std::move(item));

    return drops;
}
