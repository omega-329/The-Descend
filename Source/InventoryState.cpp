#include "../Header/InventoryState.h"
#include "../Header/Game.h"
#include "../Header/Pauzestate.h"
#include "../Header/Armor.h"
#include "../Header/Weapon.h"
#include "../Header/Flask.h"
#include <algorithm>
#include <iostream>

InventoryState::InventoryState(Game& game, Player& player, sf::Font& font)
    : game(game), player(player), font(font)
{
    if (!player.getParty().getMembers().empty()) {
        selectedCharIndex = 0;
    }
}

void InventoryState::handleEvent(const sf::Event& event)
{
    if (event.is<sf::Event::KeyPressed>())
    {
        auto code = event.getIf<sf::Event::KeyPressed>()->code;

        // I toggles the inventory shut from any layer, just like Escape.
        if (code == sf::Keyboard::Key::I)
        {
            game.popState();
            return;
        }

        if (currentLayer == MenuLayer::LAYER_CHARACTERS)
        {
            if (code == sf::Keyboard::Key::Escape) {
                game.popState();
            }
            else if (code == sf::Keyboard::Key::Down) {
                if (selectedCharIndex < player.getParty().getMembers().size() - 1 && player.getParty().getMembers().size()>0) {
                    selectedCharIndex++;
                    game.getUiSounds().button();
                }
            }
            else if (code == sf::Keyboard::Key::Up) {
                if (selectedCharIndex > 0) {
                    selectedCharIndex--;
                    game.getUiSounds().button();
                }
            }
            else if (code == sf::Keyboard::Key::Enter) {
                game.getUiSounds().select();
                currentLayer = MenuLayer::LAYER_ACTIONS;
                selectedActionIndex = 0;
            }
        }
        else if (currentLayer == MenuLayer::LAYER_ACTIONS)
        {
            if (code == sf::Keyboard::Key::Escape) {
                currentLayer = MenuLayer::LAYER_CHARACTERS;
            }
            else if (code == sf::Keyboard::Key::Down) {
                selectedActionIndex = (selectedActionIndex + 1) % 3;
                game.getUiSounds().button();
            }
            else if (code == sf::Keyboard::Key::Up) {
                selectedActionIndex = (selectedActionIndex + 2) % 3;
                game.getUiSounds().button();
            }
            else if (code == sf::Keyboard::Key::Enter) {
                if (!getFilteredItems().empty()) {
                    game.getUiSounds().select();
                    currentLayer = MenuLayer::LAYER_ITEMS;
                    selectedItemIndex = 0;
                }
            }
        }
        else if (currentLayer == MenuLayer::LAYER_ITEMS)
        {
            auto items = getFilteredItems();

            if (code == sf::Keyboard::Key::Escape) {
                currentLayer = MenuLayer::LAYER_ACTIONS;
            }
            else if (code == sf::Keyboard::Key::Down) {
                if (selectedItemIndex < items.size() - 1) {
                    selectedItemIndex++;
                    game.getUiSounds().button();
                }
            }
            else if (code == sf::Keyboard::Key::Up) {
                if (selectedItemIndex > 0) {
                    selectedItemIndex--;
                    game.getUiSounds().button();
                }
            }
            else if (code == sf::Keyboard::Key::Enter) {
                game.getUiSounds().select();
                equipOrUseItem(items[selectedItemIndex]);
                items = getFilteredItems();
                if (!items.empty() && selectedItemIndex >= (int)items.size())
                    selectedItemIndex = (int)items.size() - 1;
            }
        }
    }
}


std::vector<Item*> InventoryState::getFilteredItems() const
{
    std::vector<Item*> filtered;
    const auto& allItems = player.getInventory().getItems();

    for (const auto& uPtr : allItems) {
        Item* rawPtr = uPtr.get();

        if (selectedActionIndex == 0 && dynamic_cast<armor*>(rawPtr)) {
            filtered.push_back(rawPtr);
        }
        else if (selectedActionIndex == 1 && dynamic_cast<flasks*>(rawPtr)) {
            filtered.push_back(rawPtr);
        }
        else if (selectedActionIndex == 2 && dynamic_cast<weapons*>(rawPtr)) {
            filtered.push_back(rawPtr);
        }
    }
    return filtered;
}

Character* InventoryState::holderOf(Item* item) const
{
    for (auto& member : player.getParty().getMembers())
    {
        if (auto* w = dynamic_cast<weapons*>(item))
            if (member.getEquippedWeapon() == w)
                return &member;

        if (auto* a = dynamic_cast<armor*>(item))
            if (member.getEquippedArmor() == a)
                return &member;
    }

    return nullptr;
}

void InventoryState::equipOrUseItem(Item* item)
{
    if (player.getParty().getMembers().empty())
        return;

    auto& character = player.getParty().getMembers()[selectedCharIndex];

    // Equipment is unique: an item already held by another hunter stays there.
    Character* holder = holderOf(item);
    if (holder != nullptr && holder != &character)
    {
        statusMessage = holder->getName() + " already carries " + item->getName() + ".";
        return;
    }

    if (auto* w = dynamic_cast<weapons*>(item))
    {
        if (character.getEquippedWeapon() == w)      // press again to put it away
        {
            character.equipWeapon(nullptr);
            statusMessage = character.getName() + " puts away " + w->getName() + ".";
        }
        else
        {
            character.equipWeapon(w);
            statusMessage = character.getName() + " equips " + w->getName() + ".";
        }
    }
    else if (auto* a = dynamic_cast<armor*>(item))
    {
        if (character.getEquippedArmor() == a)
        {
            character.equipArmor(nullptr);
            statusMessage = character.getName() + " takes off " + a->getName() + ".";
        }
        else
        {
            character.equipArmor(a);
            statusMessage = character.getName() + " wears " + a->getName() + ".";
        }
    }
    else if (auto* f = dynamic_cast<flasks*>(item))
    {
        // On the map only plain healing flasks work. Armor buffs, bombs and
        // StoneKin (heal + armor) need a fight to have any effect.
        if (f->isBattleOnly())
        {
            statusMessage = f->getName() + " only works during a fight.";
            return;
        }

        character.applyLimbEffect(f->getHealing());
        statusMessage = character.getName() + " drinks " + f->getName() + ".";
        player.getInventory().consume(f);
    }
}
void InventoryState::draw(sf::RenderWindow& window)
{
    sf::Text title(font,"HUNTING SQUAD", 30);
    title.setPosition({50, 20});
    window.draw(title);

    sf::Text hint(font, "I / ESC  close", 18);
    hint.setFillColor(sf::Color(110, 110, 110));
    hint.setPosition({1010.f, 26.f});
    window.draw(hint);

    auto& members = player.getParty().getMembers();

    for (size_t i = 0; i < members.size(); ++i)
    {
        sf::Text nameText(font,members[i].getName(), 24);
        nameText.setPosition({50, 80.f + i * 40});

        if (i == selectedCharIndex) {
            nameText.setFillColor(sf::Color::Yellow);
            nameText.setStyle(sf::Text::Bold);
        } else {
            nameText.setFillColor(sf::Color::White);
        }
        window.draw(nameText);
    }

    if (currentLayer == MenuLayer::LAYER_ACTIONS || currentLayer == MenuLayer::LAYER_ITEMS)
    {
        std::vector<std::string> actions = {"Armor", "Flasks", "Weapons"};

        for (int i = 0; i < 3; ++i) {
            sf::Text actionText(font,actions[i], 24);
            actionText.setPosition({300, 80.f + i * 40});

            if (i == selectedActionIndex) {
                if (currentLayer == MenuLayer::LAYER_ITEMS)
                    actionText.setFillColor(sf::Color::Green);
                else
                    actionText.setFillColor(sf::Color::Yellow);
            } else {
                actionText.setFillColor(sf::Color(150, 150, 150));
            }
            window.draw(actionText);
        }
    }

    if (currentLayer == MenuLayer::LAYER_ITEMS)
    {
        auto items = getFilteredItems();

        auto& currentCharacter = player.getParty().getMembers()[selectedCharIndex];

        if (items.empty()) {
            sf::Text emptyText(font, "No items.", 20);
            emptyText.setPosition({500.f, 80.f});
            window.draw(emptyText);
        }

        for (size_t i = 0; i < items.size(); ++i)
        {
            std::string displayName = items[i]->getName();
            if (items[i]->getQuantity() > 1) {
                displayName += " x" + std::to_string(items[i]->getQuantity());
            }

            Character* holder = holderOf(items[i]);
            const bool isEquipped = (holder == &currentCharacter);
            const bool isTaken = (holder != nullptr && !isEquipped);

            if (isEquipped) {
                displayName += " [E]";
            }
            else if (isTaken) {
                displayName += "  (" + holder->getName() + ")";
            }

            sf::Text itemText(font, displayName, 24);
            itemText.setPosition({500, 80 + i * 40.f});

            if (i == selectedItemIndex) {
                if (isEquipped) itemText.setFillColor(sf::Color(255, 165, 0));
                else if (isTaken) itemText.setFillColor(sf::Color(100, 100, 100));
                else itemText.setFillColor(sf::Color::Yellow);
            }
            else {
                if (isEquipped) itemText.setFillColor(sf::Color::Cyan);
                else if (isTaken) itemText.setFillColor(sf::Color(80, 80, 80));
                else itemText.setFillColor(sf::Color::White);
            }

            window.draw(itemText);
        }
    }

    drawLimbStatus(window);

    if (!statusMessage.empty())
    {
        sf::Text status(font, statusMessage, 20);
        status.setFillColor(sf::Color(200, 195, 120));
        status.setPosition({50.f, 745.f});
        window.draw(status);
    }
}

void InventoryState::drawLimbStatus(sf::RenderWindow& window)
{
    const auto& members = player.getParty().getMembers();
    if (members.empty() ||
        selectedCharIndex < 0 ||
        selectedCharIndex >= static_cast<int>(members.size()))
        return;

    const Character& character = members[selectedCharIndex];
    const auto& limbs = character.getLimbs();

    constexpr float panelX = 24.f;
    constexpr float panelW = 1152.f;
    constexpr float panelBottom = 730.f;
    constexpr int columns = 6;
    constexpr float rowHeight = 24.f;
    constexpr float columnWidth = 180.f;

    int intact = 0;
    for (const Limb& limb : limbs)
        if (limb.getIntact())
            ++intact;

    const int rows = std::max(1, (static_cast<int>(limbs.size()) + columns - 1) / columns);
    const float panelH = 36.f + rows * rowHeight + 8.f;
    const float panelY = panelBottom - panelH;

    sf::RectangleShape panel({panelW, panelH});
    panel.setPosition({panelX, panelY});
    panel.setFillColor(sf::Color(14, 14, 17, 230));
    panel.setOutlineColor(sf::Color(70, 60, 60));
    panel.setOutlineThickness(1.f);
    window.draw(panel);

    sf::Text heading(font,
                     character.getName() + " - LIMBS (" +
                     std::to_string(intact) + "/" + std::to_string(limbs.size()) + " intact)",
                     18);
    heading.setFillColor(sf::Color(150, 40, 40));
    heading.setPosition({panelX + 12.f, panelY + 7.f});
    window.draw(heading);

    const float startX = panelX + 12.f;
    float x = startX;
    float y = panelY + 34.f;

    for (std::size_t i = 0; i < limbs.size(); ++i)
    {
        if (i > 0 && i % columns == 0)
        {
            x = startX;
            y += rowHeight;
        }

        const Limb& limb = limbs[i];
        std::string label = limb.getName();
        sf::Color color;

        if (!limb.getIntact())
        {
            label += " [severed]";
            color = sf::Color(80, 80, 80);
        }
        else
        {
            const float max = limb.getMaxHP();
            const float ratio = max > 0.f ? limb.getHP() / max : 0.f;
            label += " " + std::to_string(static_cast<int>(limb.getHP())) +
                     "/" + std::to_string(static_cast<int>(max));

            if (ratio > 0.5f)
                color = sf::Color(120, 210, 130);
            else if (ratio > 0.25f)
                color = sf::Color(220, 200, 120);
            else
                color = sf::Color(210, 90, 90);
        }

        sf::Text limbText(font, label, 16);
        limbText.setFillColor(color);
        limbText.setPosition({x, y});
        window.draw(limbText);

        x += columnWidth;
    }
}
