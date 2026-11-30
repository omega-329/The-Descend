//
// Created by omega on 06.12.2025.
//

#ifndef OOP_CHARACTER_H
#define OOP_CHARACTER_H

#pragma once
#include "Entity.h"
#include "Weapon.h"
#include "Armor.h"

class Character : public Entity
{
private:
    // Non-owning. The items themselves live in PlayerInventory for the whole
    // run, so a character just points at the one it took. That is what makes
    // equipment unique: whoever's pointer is set is the only one who has it.
    weapons* equippedWeapon = nullptr;
    armor* equippedArmor = nullptr;

    // Used while nothing is equipped, so getWeapon()/getArmor() never dangle.
    weapons bareHands;
    armor noArmor;

    float armorBonus = 0.f;   // flask buff, cleared when the encounter ends
    bool guard = false;

public:
    using Entity::Entity;

    // nullptr means "unequip". Callers are responsible for not handing the
    // same item to two characters.
    void equipWeapon(weapons* w);
    void equipArmor(armor* a);

    [[nodiscard]] weapons* getEquippedWeapon() const;
    [[nodiscard]] armor* getEquippedArmor() const;

    // Temporary armor from a flask. Lasts only the current encounter.
    void addArmorBonus(float amount);
    [[nodiscard]] float getArmorBonus() const;
    void clearArmorBonus();

    void setGuarding(bool val);
    [[nodiscard]] bool getGuarding() const;

    weapons& getWeapon();
    [[nodiscard]] const armor& getArmor() const;
    void applyLimbEffect(float amount);

    // Battle sprite helpers. The texture itself is owned by PlayingState;
    // the sprite only keeps a non-owning pointer to it.
    void setTexture(const sf::Texture& texture);
    void setPosition(float x, float y);
    void setSpriteScale(float scale);
    void draw(sf::RenderWindow& window) const;
};
#endif //OOP_CHARACTER_H
