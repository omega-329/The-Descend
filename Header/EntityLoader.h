//
// Created by omega on 10.01.2026.
//

#ifndef OOP_ENTITYLOADER_H
#define OOP_ENTITYLOADER_H
#pragma once
#include <cstddef>
#include <vector>
#include <string>
#include "Entity.h"

// entities.txt layout: the first kHunterCount entities are playable hunters,
// everything after them is a monster. PlayingState and Codex both rely on this,
// so the number lives here instead of being hardcoded in each of them.
inline constexpr std::size_t kHunterCount = 12;

std::vector<Entity> loadEntities(const std::string& path);

#endif //OOP_ENTITYLOADER_H