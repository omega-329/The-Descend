#include "../Header/Combat.h"
#include "../Header/Flask.h"
#include <algorithm>
Combat::Combat(std::vector<Character>& p, Enemies e)
    : party(p), enemy(std::move(e))
{
    std::random_device rd;
    gen.seed(rd());

    // Hunters can carry wounds from earlier fights. If the first slot is
    // already dead, hand the opening turn to the next living member (or to the
    // enemy if the whole party is gone).
    if (!party.empty() && !party[0].isAlive())
        nextTurn();
}

// Flask armor buffs only last for this encounter. Clearing here means the
// party walks out of every fight with its normal equipment reduction again.
Combat::~Combat()
{
    for (auto& member : party)
        member.clearArmorBonus();
}


int Combat::getRandomIntactLimb(Entity& e)
{
    std::vector<int> valid;
    for (int i = 0; i < e.getLimbCount(); ++i)
        if (e.getLimb(i).getIntact()) valid.push_back(i);

    if (valid.empty()) return -1;
    std::uniform_int_distribution<> dist(0, valid.size() - 1);
    return valid[dist(gen)];
}

template<typename T>
int Combat::getRandomLivingEntity(std::vector<T>& list)
{
    std::vector<int> alive;
    for (int i = 0; i < list.size(); ++i) {
        if (list[i].isAlive()) alive.push_back(i);
    }
    if (alive.empty()) return -1;
    std::uniform_int_distribution<> dist(0, alive.size() - 1);
    return alive[dist(gen)];
}

template int Combat::getRandomLivingEntity<Character>(std::vector<Character>&);
template int Combat::getRandomLivingEntity<Enemies>(std::vector<Enemies>&);

bool Combat::isPlayerTurn() const { return playerTurn; }
int Combat::getCurrentCharacterIndex() const { return currentTurnIndex; }
std::string Combat::getLastMessage() const { return combatLog; }

void Combat::playerGuard()
{
    party[currentTurnIndex].setGuarding(true);
    combatLog = party[currentTurnIndex].getName() + " guards.";
    nextTurn();
}

void Combat::playerAttack(int limbIndex)
{
    Character& attacker = party[currentTurnIndex];
    Enemies& target = enemy;

    Limb& targetLimb = target.getLimb(limbIndex);

    // A severed limb is gone for good: it must not keep soaking hits, so the
    // strike is refused and the turn is not consumed.
    if (!targetLimb.getIntact())
    {
        combatLog = targetLimb.getName() + " is already severed.";
        return;
    }

    // Same rule as monsters: a random intact limb does the swinging, and its
    // own DMG is added on top of whatever the hunter is holding.
    const int attackLimb = getRandomIntactLimb(attacker);
    if (attackLimb == -1)
    {
        combatLog = attacker.getName() + " has nothing left to swing with.";
        return;
    }

    Limb& limb = attacker.getLimb(attackLimb);

    // Only an actual equipped weapon can miss. Bare hands (bareHands) and
    // monster limbs have no miss stat, so those attacks always land.
    if (const weapons* weapon = attacker.getEquippedWeapon())
    {
        const float missChance = std::clamp(weapon->getMiss(), 0.f, 100.f);
        std::uniform_real_distribution<float> missRoll(0.f, 100.f);

        if (missChance > 0.f && missRoll(gen) < missChance)
        {
            combatLog = attacker.getName() + " (" + limb.getName() + ") misses " +
                        targetLimb.getName() + ".";
            // A miss still costs the turn, otherwise it would be a free reroll.
            nextTurn();
            return;
        }
    }

    const float dmg = limb.getDMG() + attacker.getWeapon().interact();

    targetLimb.setHP(targetLimb.getHP() - dmg);

    combatLog = attacker.getName() + " (" + limb.getName() + ") hits " +
                targetLimb.getName() + " for " + std::to_string((int)dmg);

    if (targetLimb.getHP() <= 0) {
        targetLimb.setSevered();
        combatLog += " (Severed!)";
    }

    int severed = 0;
    for (const auto& l : target.getLimbs())
    {
        if (!l.getIntact())
            severed++;
        if (target.getLimbCount() == severed)
            target.Kill();
    }
    nextTurn();
}

// Bomb-style flasks pick one still-attached enemy limb and hit it directly.
std::string Combat::damageEnemyWithFlask(float dmg)
{
    if (!enemy.isAlive())
        return "There is nothing left to hit.";

    const int limbIdx = getRandomIntactLimb(enemy);
    if (limbIdx == -1)
        return "There is nothing left to hit.";

    Limb& limb = enemy.getLimb(limbIdx);
    limb.setHP(limb.getHP() - dmg);

    std::string msg = "hits " + limb.getName() + " for " + std::to_string((int)dmg);
    if (limb.getHP() <= 0)
    {
        limb.setSevered();
        msg += " (Severed!)";
    }

    int severed = 0;
    for (const auto& l : enemy.getLimbs())
        if (!l.getIntact()) ++severed;
    if (severed == enemy.getLimbCount())
        enemy.Kill();

    return msg;
}

void Combat::playerUseItem(Item& item)
{
    Character& user = party[currentTurnIndex];

    if (auto* f = dynamic_cast<flasks*>(&item))
    {
        if (f->getDamage() != 0.f)
        {
            // Damage flasks are bombs: they hurt the enemy, not the drinker.
            combatLog = user.getName() + " throws " + f->getName() + " which " +
                        damageEnemyWithFlask(f->getDamage()) + ".";
        }
        else
        {
            // Healing restores the user's limbs; armor buffs add on top of the
            // equipped armor for the rest of this encounter. StoneKin has both.
            if (f->getHealing() != 0.f)
                user.applyLimbEffect(f->getHealing());
            if (f->getArmorBonus() != 0.f)
                user.addArmorBonus(f->getArmorBonus());
            combatLog = user.getName() + " drinks " + f->getName() + ".";
        }
    }
    else
    {
        // Defensive fallback for any future consumable that is not a flask.
        user.applyLimbEffect(item.interact());
        combatLog = user.getName() + " used " + item.getName() + ".";
    }

    // Using an item costs the hunter's turn, exactly like attacking would.
    nextTurn();
}

void Combat::processEnemyTurn()
{
    int targetIdx   = getRandomLivingEntity(party);

    if (targetIdx == -1) {
        return;
    }

    Enemies& attacker = enemy;
    Character& target = party[targetIdx];

    int limbIdxE = getRandomIntactLimb(attacker);
    int limbIdx  = getRandomIntactLimb(target);

    if (limbIdx == -1 || limbIdxE == -1) {
        return;
    }

    float dmg = attacker.getLimb(limbIdxE).getDMG();
    if (target.getGuarding()) dmg /= 2.0f;

    // Armor works as a percentage reduction (30 = 30% less damage). A flask
    // buff adds to the equipped armor for this encounter only. Capped at 95%
    // so no set ever makes a hunter literally untouchable.
    const float reduction = std::clamp(target.getArmor().getDamageReduction() +
                                       target.getArmorBonus(), 0.f, 95.f);
    dmg *= (1.f - reduction / 100.f);

    Limb& limb = target.getLimb(limbIdx);
    limb.setHP(limb.getHP() - dmg);

    if (limb.getHP() <= 0)
        limb.setSevered();

    int severed = 0;

    for (const auto& l : target.getLimbs())
    {
        if (!l.getIntact())
            severed++;
        if (target.getLimbCount() == severed)
            target.Kill();
    }
    combatLog = attacker.getName() + " attacks " + target.getName() + " for " + std::to_string((int)dmg);

    if (target.getEquippedArmor() != nullptr)
        combatLog += " (" + target.getEquippedArmor()->getName() + " -" +
                     std::to_string(static_cast<int>(reduction)) + "%)";

    for(auto& p : party) p.setGuarding(false);

    // Hand the turn back to the first hunter still standing. Starting at -1
    // makes nextTurn() skip any dead slots instead of reviving slot 0.
    currentTurnIndex = -1;
    nextTurn();
}

void Combat::nextTurn()
{
    do
    {
        currentTurnIndex++;
        if (currentTurnIndex >= party.size()) {
            playerTurn = false;
            currentTurnIndex = 0;
            return;
        }
    }while (!party[currentTurnIndex].isAlive());
    playerTurn = true;
}
void Combat::playerPass()
{
    party[currentTurnIndex].setGuarding(false);
    combatLog = party[currentTurnIndex].getName() + " didn't pay attention.";
    nextTurn();
}
bool Combat::isVictory()
{
        if (!enemy.isAlive()) return true;
    return false;
}
bool Combat::isDefeat() const
{
    for (auto& hero : party) {
        if (hero.isAlive()) return false;
    }
    return true;
}