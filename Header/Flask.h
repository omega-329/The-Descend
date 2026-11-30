
#ifndef OOP_FLASKS_H
#define OOP_FLASKS_H

#include "Item.h"

class flasks : public Item
{
protected:
    float dmg=0, hpAdd=40, armorAdd=0;
public:
    flasks()=default;
    flasks(float dmg, float hpAdd, float armorAdd,const std::string& nume,const std::string& descriere);
    float interact () override;
    [[nodiscard]] bool isConsumable() const override;

    // Used to tell flask kinds apart (healing / enemy damage / armor buff).
    [[nodiscard]] float getDamage() const { return dmg; }
    [[nodiscard]] float getHealing() const { return hpAdd; }
    [[nodiscard]] float getArmorBonus() const { return armorAdd; }

    // Pure healing can be drunk on the map; anything with a damage or armor
    // component (including StoneKin's heal+armor mix) is combat-only.
    [[nodiscard]] bool isBattleOnly() const { return dmg != 0.f || armorAdd != 0.f; }
};
#endif //OOP_FLASKS_H