#include "../Header/Character.h"

void Character::equipWeapon(weapons* noww)
{
        equippedWeapon = noww;
}

void Character::equipArmor(armor* nowa)
{
        equippedArmor = nowa;
}
weapons* Character::getEquippedWeapon() const
{
        return equippedWeapon;
}
armor* Character::getEquippedArmor() const
{
        return equippedArmor;
}
void Character::addArmorBonus(float amount)
{
        armorBonus += amount;
}
float Character::getArmorBonus() const
{
        return armorBonus;
}
void Character::clearArmorBonus()
{
        armorBonus = 0.f;
}
bool Character::getGuarding() const
{
        return guard;
}
void Character::setGuarding(bool val)
{
        guard=val;
}
weapons& Character::getWeapon() { return equippedWeapon ? *equippedWeapon : bareHands; }
const armor& Character::getArmor() const { return equippedArmor ? *equippedArmor : noArmor; }
void Character::applyLimbEffect(float amount)
{
    for (int i = 0; i < getLimbCount(); ++i) {
        getLimb(i).setHP(getLimb(i).getHP() + amount);
    }
}
void Character::setTexture(const sf::Texture& texture)
{
    sprite.setTexture(texture, true);
    const sf::FloatRect bounds = sprite.getLocalBounds();
    sprite.setOrigin({bounds.size.x / 2.f, bounds.size.y / 2.f});
}
void Character::setPosition(float x, float y)
{
    sprite.setPosition({x, y});
}
void Character::setSpriteScale(float scale)
{
    sprite.setScale({scale, scale});
}
void Character::draw(sf::RenderWindow& window) const
{
    // A fallen hunter vanishes, but its battle slot stays reserved because
    // positions are assigned by party index, never re-packed.
    if (isAlive())
        window.draw(sprite);
}
