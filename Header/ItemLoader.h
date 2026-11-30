

#ifndef OOP_ITEMLOADER_H
#define OOP_ITEMLOADER_H

#pragma once
#include <vector>
#include <memory>
#include <random>
#include <string>
#include "Item.h"

std::vector<std::unique_ptr<Item>> loadItemsFromFile(const std::string& path);

// A fresh random loadout: 4 weapons, 4 armor and 3 consumables (one healing,
// one enemy-damage, one armor-buff). All are distinct items from the data file.
std::vector<std::unique_ptr<Item>> loadStartingItems(const std::string& path, std::mt19937& rng);

// Loot for one defeated enemy: 1 random weapon or armor, 3 healing flasks,
// and 1 or 2 armor-buff/bomb flasks.
std::vector<std::unique_ptr<Item>> loadDropItems(const std::string& path, std::mt19937& rng);

#endif //OOP_ITEMLOADER_H