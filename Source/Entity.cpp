
#include "../Header/Entity.h"

namespace
{
    const sf::Texture& blankTexture()
    {
        static const sf::Texture blank;
        return blank;
    }
}

Entity::Entity(std::string name, std::string description, std::vector<Limb> limbs, const sf::Texture& texture)
    : name(std::move(name)), description(std::move(description)), limbs(std::move(limbs)), sprite(texture)
{}
Entity::Entity(std::string name, std::string description, std::vector<Limb> limbs)
    : name(std::move(name)), description(std::move(description)), limbs(std::move(limbs)), sprite(blankTexture())
{}
bool Entity::isAlive() const
{
    return alive;
}
void Entity::Kill()
{
    alive = false;
}
bool Entity::isUnlocked() const
{
    return unlocked;
}
void Entity::Unlock()
{
    unlocked = true;
}
const Limb& Entity::getLimb(int i) const
{
    return limbs[i];
}
Limb& Entity::getLimb(int i)
{
    return limbs[i];
}
const std::string& Entity::getName() const
{
    return name;
}
int Entity::getLimbCount() const
{
    return limbs.size();
}
const std::string& Entity::getDescription() const
{
    return description;
}