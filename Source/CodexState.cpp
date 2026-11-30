#include "../Header/CodexState.h"
#include "../Header/Game.h"
#include "../Header/Entity.h"
#include "../Header/Limb.h"

#include <algorithm>
#include <sstream>

namespace
{
    constexpr float kWidth         = 1200.f;
    constexpr float kColumnWidth   = kWidth / 3.f;   // 400
    constexpr float kRightX        = kColumnWidth;
    constexpr float kRightWidth    = kWidth - kRightX; // 800
    constexpr float kContentTop    = 96.f;
    constexpr float kContentBottom = 742.f;

    constexpr float kListRowHeight = 30.f;

    constexpr float kPortraitX = 440.f;
    constexpr float kPortraitY = 219.f;
    constexpr float kPortraitW = 320.f;
    constexpr float kPortraitH = 400.f;

    constexpr float kEntityTextX = kColumnWidth * 2.f + 20.f; // 820
    constexpr float kItemTextX   = kRightX + 20.f;            // 420
    constexpr float kDescTop     = 148.f;
    constexpr float kDividerY    = 420.f;

    constexpr float kStatsTop        = 490.f;
    constexpr float kStatsRowHeight  = 26.f;
    constexpr int   kStatsRows       = 9;

    // How many rows of the left column fit between kContentTop and kContentBottom.
    constexpr int kListRows = 20;

    constexpr const char* kLockedName        = "???";
    constexpr const char* kLockedDescription = "No record. This one has not crossed your path yet.";
    constexpr const char* kLockedStats       = "No data.";

    const char* categoryLabel(CodexCategory category)
    {
        switch (category)
        {
            case CodexCategory::Monsters:    return "MONSTERS";
            case CodexCategory::Characters:  return "CHARACTERS";
            case CodexCategory::Weapons:     return "WEAPONS";
            case CodexCategory::Armors:      return "ARMORS";
            case CodexCategory::Consumables: return "CONSUMABLES";
            default:                         return "";
        }
    }

    std::size_t categoryIndex(CodexCategory category)
    {
        return static_cast<std::size_t>(category);
    }

    std::string number(float value)
    {
        std::ostringstream out;
        out << value;
        return out.str();
    }

    // Naive word wrap: SFML has no built-in wrapping, so we measure as we go.
    std::string wrapText(const sf::Font& font,
                         const std::string& text,
                         unsigned size,
                         float maxWidth,
                         int maxLines)
    {
        sf::Text measure(font, "", size);
        std::istringstream words(text);

        std::string word;
        std::string line;
        std::string result;
        int lines = 0;

        while (words >> word)
        {
            std::string candidate = line.empty() ? word : line + " " + word;
            measure.setString(candidate);

            if (!line.empty() && measure.getLocalBounds().size.x > maxWidth)
            {
                if (lines + 1 >= maxLines)
                {
                    result += line + " ...";
                    return result;
                }

                result += line + "\n";
                line = word;
                ++lines;
            }
            else
            {
                line = candidate;
            }
        }

        if (!line.empty())
            result += line;

        return result;
    }
}

CodexState::CodexState(Game& game)
    : game(game)
    , monsters(game.getCodex().monsters())
    , characters(game.getCodex().characters())
    , weapons(game.getCodex().weapons())
    , armors(game.getCodex().armors())
    , consumables(game.getCodex().consumables())
    , title(game.getFont(), "THE CODEX", 44)
    , hint(game.getFont(),
           "UP/DOWN  browse      ENTER  expand/collapse      LEFT/RIGHT  turn page      ESC  back",
           18)
{
    const float creatureDescWidth = kColumnWidth - 40.f;
    const float itemDescWidth     = kRightWidth - 40.f;

    auto addCreature = [&](const Entity& entity, CodexCategory category)
    {
        entries.push_back({&entity, nullptr, category});
        wrappedDescriptions.push_back(
            wrapText(game.getFont(), entity.getDescription(), 20, creatureDescWidth, 10));
    };

    auto addItem = [&](const ItemEntry& item, CodexCategory category)
    {
        entries.push_back({nullptr, &item, category});
        wrappedDescriptions.push_back(
            wrapText(game.getFont(), item.description, 20, itemDescWidth, 6));
    };

    for (const Entity& monster : monsters)
        addCreature(monster, CodexCategory::Monsters);

    for (const Entity& character : characters)
        addCreature(character, CodexCategory::Characters);

    for (const ItemEntry& weapon : weapons)
        addItem(weapon, CodexCategory::Weapons);

    for (const ItemEntry& armor : armors)
        addItem(armor, CodexCategory::Armors);

    for (const ItemEntry& consumable : consumables)
        addItem(consumable, CodexCategory::Consumables);

    title.setOrigin(title.getLocalBounds().getCenter());
    title.setPosition({kWidth / 2.f, 42.f});
    title.setFillColor(sf::Color(190, 40, 40));

    hint.setOrigin(hint.getLocalBounds().getCenter());
    hint.setPosition({kWidth / 2.f, 772.f});
    hint.setFillColor(sf::Color(110, 110, 110));

    selectedEntry = entries.empty() ? -1 : 0;
    rebuildLines();
}

void CodexState::rebuildLines()
{
    const bool wasHeader = selectedLine >= 0 &&
                           selectedLine < static_cast<int>(lines.size()) &&
                           lines[selectedLine].header;
    const CodexCategory oldHeaderCategory =
        wasHeader ? lines[selectedLine].category : CodexCategory::Monsters;
    const int keepEntry = selectedEntry;

    lines.clear();

    auto addCategory = [&](CodexCategory category, int first, int count)
    {
        const std::size_t index = categoryIndex(category);
        lines.push_back({categoryLabel(category), true, -1, category});

        if (collapsed[index] || count <= 0)
            return;

        for (int i = first; i < first + count; ++i)
            lines.push_back({"", false, i, category});
    };

    int cursor = 0;
    addCategory(CodexCategory::Monsters,    cursor, static_cast<int>(monsters.size()));    cursor += static_cast<int>(monsters.size());
    addCategory(CodexCategory::Characters,  cursor, static_cast<int>(characters.size()));  cursor += static_cast<int>(characters.size());
    addCategory(CodexCategory::Weapons,     cursor, static_cast<int>(weapons.size()));     cursor += static_cast<int>(weapons.size());
    addCategory(CodexCategory::Armors,      cursor, static_cast<int>(armors.size()));      cursor += static_cast<int>(armors.size());
    addCategory(CodexCategory::Consumables, cursor, static_cast<int>(consumables.size()));

    int target = -1;

    if (wasHeader)
    {
        for (int i = 0; i < static_cast<int>(lines.size()); ++i)
            if (lines[i].header && lines[i].category == oldHeaderCategory)
            {
                target = i;
                break;
            }
    }
    else if (keepEntry >= 0)
    {
        for (int i = 0; i < static_cast<int>(lines.size()); ++i)
            if (lines[i].entry == keepEntry)
            {
                target = i;
                break;
            }

        // The entry's category may have just been collapsed. Fall back to the
        // header so the player still knows where the selection went.
        if (target < 0 && keepEntry < static_cast<int>(entries.size()))
        {
            const CodexCategory category = entries[keepEntry].category;
            for (int i = 0; i < static_cast<int>(lines.size()); ++i)
                if (lines[i].header && lines[i].category == category)
                {
                    target = i;
                    break;
                }
        }
    }

    if (target < 0 && !lines.empty())
        target = 0;

    selectedLine = target;
    if (selectedLine >= 0 && lines[selectedLine].entry >= 0)
        selectedEntry = lines[selectedLine].entry;

    ensureSelectionVisible();
}

bool CodexState::isLocked(int index) const
{
    if (index < 0 || index >= static_cast<int>(entries.size()))
        return false;

    const Entry& entry = entries[index];
    if (entry.entity)
        return !game.getCodex().isSeen(entry.entity->getName());
    if (entry.item)
        return !game.getCodex().isItemSeen(entry.item->name);
    return false;
}

bool CodexState::currentIsItem() const
{
    return selectedEntry >= 0 &&
           selectedEntry < static_cast<int>(entries.size()) &&
           entries[selectedEntry].item != nullptr;
}

void CodexState::moveSelection(int delta)
{
    if (lines.empty())
        return;

    selectedLine = std::clamp(selectedLine + delta, 0, static_cast<int>(lines.size()) - 1);

    const Line& line = lines[selectedLine];
    if (!line.header)
    {
        selectedEntry = line.entry;
        statsPage = 0;                   // a different entry has different stats
    }

    ensureSelectionVisible();
}

void CodexState::ensureSelectionVisible()
{
    if (lines.empty())
        return;

    const int maxOffset = std::max(0, static_cast<int>(lines.size()) - kListRows);

    if (selectedLine < listOffset)
        listOffset = selectedLine;
    else if (selectedLine >= listOffset + kListRows)
        listOffset = selectedLine - kListRows + 1;

    listOffset = std::clamp(listOffset, 0, maxOffset);
}

int CodexState::pageCount() const
{
    if (selectedEntry < 0 || selectedEntry >= static_cast<int>(entries.size()))
        return 1;

    const Entity* entity = entries[selectedEntry].entity;
    if (!entity)
        return 1;

    return std::max(1, (entity->getLimbCount() + kStatsRows - 1) / kStatsRows);
}

int CodexState::lastPage() const
{
    return pageCount() - 1;
}

void CodexState::handleEvent(const sf::Event& event)
{
    auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key)
        return;

    switch (key->code)
    {
        case sf::Keyboard::Key::Up:
        {
            const int before = selectedLine;
            moveSelection(-1);
            if (selectedLine != before)
                game.getUiSounds().button();
            break;
        }

        case sf::Keyboard::Key::Down:
        {
            const int before = selectedLine;
            moveSelection(1);
            if (selectedLine != before)
                game.getUiSounds().button();
            break;
        }

        case sf::Keyboard::Key::Left:
            if (!currentIsItem() && !isLocked(selectedEntry) && statsPage > 0)
            {
                --statsPage;
                game.getUiSounds().button();
            }
            break;

        case sf::Keyboard::Key::Right:
            if (!currentIsItem() && !isLocked(selectedEntry) && statsPage < lastPage())
            {
                ++statsPage;
                game.getUiSounds().button();
            }
            break;

        case sf::Keyboard::Key::Enter:
            if (selectedLine >= 0 && selectedLine < static_cast<int>(lines.size()) &&
                lines[selectedLine].header)
            {
                const std::size_t index = categoryIndex(lines[selectedLine].category);
                collapsed[index] = !collapsed[index];
                game.getUiSounds().select();
                rebuildLines();
            }
            break;

        case sf::Keyboard::Key::Escape:
            game.popState();
            return;                  // pop is applied at a safe point in run()

        default:
            break;
    }
}

void CodexState::update(float)
{
}

void CodexState::draw(sf::RenderWindow& window)
{
    window.clear(sf::Color(9, 9, 11));

    sf::Font& font = game.getFont();

    const float contentHeight = kContentBottom - kContentTop;

    // Left column: always present.
    sf::RectangleShape column({kColumnWidth, contentHeight});
    column.setPosition({0.f, kContentTop});
    column.setFillColor(sf::Color(16, 16, 19));
    window.draw(column);

    if (currentIsItem())
    {
        // No portrait for items: one wide panel instead of columns 2 and 3.
        sf::RectangleShape right({kRightWidth, contentHeight});
        right.setPosition({kRightX, kContentTop});
        right.setFillColor(sf::Color(11, 11, 14));
        window.draw(right);

        sf::RectangleShape hDivider({kRightWidth, 1.f});
        hDivider.setFillColor(sf::Color(70, 60, 60));
        hDivider.setPosition({kRightX, kDividerY});
        window.draw(hDivider);
    }
    else
    {
        column.setPosition({kColumnWidth, kContentTop});
        column.setFillColor(sf::Color(11, 11, 14));
        window.draw(column);

        column.setPosition({kColumnWidth * 2.f, kContentTop});
        column.setFillColor(sf::Color(16, 16, 19));
        window.draw(column);

        sf::RectangleShape divider({1.f, contentHeight});
        divider.setFillColor(sf::Color(70, 60, 60));
        divider.setPosition({kColumnWidth * 2.f, kContentTop});
        window.draw(divider);

        sf::RectangleShape hDivider({kColumnWidth, 1.f});
        hDivider.setFillColor(sf::Color(70, 60, 60));
        hDivider.setPosition({kColumnWidth * 2.f, kDividerY});
        window.draw(hDivider);
    }

    // Divider between the list and the detail area.
    sf::RectangleShape listDivider({1.f, contentHeight});
    listDivider.setFillColor(sf::Color(70, 60, 60));
    listDivider.setPosition({kColumnWidth, kContentTop});
    window.draw(listDivider);

    window.draw(title);
    drawList(window, font);

    if (currentIsItem())
    {
        drawDescription(window, font, kItemTextX);
        drawStats(window, font, kItemTextX);
    }
    else
    {
        drawPortrait(window, font);
        drawDescription(window, font, kEntityTextX);
        drawStats(window, font, kEntityTextX);
    }

    window.draw(hint);
}

void CodexState::drawList(sf::RenderWindow& window, sf::Font& font) const
{
    const float x = 24.f;
    float y = kContentTop + 12.f;

    const int first = listOffset;
    const int last = std::min(static_cast<int>(lines.size()), first + kListRows);

    for (int i = first; i < last; ++i)
    {
        const Line& line = lines[i];
        const bool isSelected = (i == selectedLine);

        std::string text;

        if (line.header)
        {
            text = line.text;
            text += collapsed[categoryIndex(line.category)] ? "  [+]" : "  [-]";
        }
        else
        {
            std::string name;
            if (isLocked(line.entry))
                name = kLockedName;
            else if (entries[line.entry].entity)
                name = entries[line.entry].entity->getName();
            else if (entries[line.entry].item)
                name = entries[line.entry].item->name;

            text = "  " + name;
        }

        if (isSelected)
            text = "> " + text;
        else
            text = "  " + text;

        sf::Text row(font, text, line.header ? 22u : 21u);

        if (isSelected)
            row.setFillColor(sf::Color::White);
        else if (line.header)
            row.setFillColor(sf::Color(150, 40, 40));
        else if (isLocked(line.entry))
            row.setFillColor(sf::Color(85, 84, 80));
        else
            row.setFillColor(sf::Color(140, 138, 130));

        row.setPosition({x, y});
        window.draw(row);

        y += kListRowHeight;
    }

    // Scroll hints, so it is obvious there is more above/below.
    if (listOffset > 0)
    {
        sf::Text up(font, "^", 18);
        up.setFillColor(sf::Color(150, 40, 40));
        up.setPosition({kColumnWidth - 24.f, kContentTop + 4.f});
        window.draw(up);
    }

    if (last < static_cast<int>(lines.size()))
    {
        sf::Text down(font, "v", 18);
        down.setFillColor(sf::Color(150, 40, 40));
        down.setPosition({kColumnWidth - 24.f, kContentBottom - 26.f});
        window.draw(down);
    }
}

void CodexState::drawPortrait(sf::RenderWindow& window, sf::Font& font) const
{
    if (selectedEntry < 0 || currentIsItem())
        return;

    // Frame first, so the selected entry always looks "placed" even if its
    // texture is missing.
    sf::RectangleShape frame({kPortraitW, kPortraitH});
    frame.setPosition({kPortraitX, kPortraitY});
    frame.setFillColor(sf::Color::Transparent);
    frame.setOutlineColor(sf::Color(60, 55, 55));
    frame.setOutlineThickness(1.f);
    window.draw(frame);

    const float centerX = kPortraitX + kPortraitW / 2.f;
    const float centerY = kPortraitY + kPortraitH / 2.f;

    if (isLocked(selectedEntry))
    {
        sf::Text mark(font, "?", 160);
        mark.setOrigin(mark.getLocalBounds().getCenter());
        mark.setPosition({centerX, centerY});
        mark.setFillColor(sf::Color(45, 45, 50));
        window.draw(mark);
        return;
    }

    const sf::Texture& texture = game.getCodex().textureFor(entries[selectedEntry].entity->getName());
    const sf::Vector2u size = texture.getSize();

    if (size.x == 0 || size.y == 0)
        return;

    // Keep the aspect ratio and fit the whole sprite inside the frame.
    const float scale = std::min(kPortraitW / static_cast<float>(size.x),
                                 kPortraitH / static_cast<float>(size.y));

    sf::Sprite sprite(texture);
    sprite.setOrigin({size.x / 2.f, size.y / 2.f});
    sprite.setScale({scale, scale});
    sprite.setPosition({centerX, centerY});
    window.draw(sprite);
}

void CodexState::drawDescription(sf::RenderWindow& window, sf::Font& font, float x) const
{
    if (selectedEntry < 0 || selectedEntry >= static_cast<int>(entries.size()))
        return;

    sf::Text heading(font, "DESCRIPTION", 20);
    heading.setFillColor(sf::Color(150, 40, 40));
    heading.setPosition({x, kContentTop + 16.f});
    window.draw(heading);

    const std::string text = isLocked(selectedEntry)
        ? std::string(kLockedDescription)
        : wrappedDescriptions[selectedEntry];

    sf::Text description(font, text, 20);
    description.setFillColor(isLocked(selectedEntry)
        ? sf::Color(120, 118, 110)
        : sf::Color(200, 198, 190));
    description.setPosition({x, kDescTop});
    window.draw(description);
}

void CodexState::drawStats(sf::RenderWindow& window, sf::Font& font, float x) const
{
    if (selectedEntry < 0 || selectedEntry >= static_cast<int>(entries.size()))
        return;

    sf::Text heading(font, "STATS", 20);
    heading.setFillColor(sf::Color(150, 40, 40));
    heading.setPosition({x, kDividerY + 14.f});
    window.draw(heading);

    if (isLocked(selectedEntry))
    {
        sf::Text none(font, kLockedStats, 19);
        none.setFillColor(sf::Color(120, 118, 110));
        none.setPosition({x, kDividerY + 48.f});
        window.draw(none);
        return;
    }

    if (currentIsItem())
    {
        drawItemStats(window, font, *entries[selectedEntry].item, x);
        return;
    }

    const Entity& entity = *entries[selectedEntry].entity;

    sf::Text nameHeader(font, "LIMB", 16);
    nameHeader.setFillColor(sf::Color(120, 118, 110));
    nameHeader.setPosition({x, kDividerY + 44.f});
    window.draw(nameHeader);

    sf::Text hpHeader(font, "HP", 16);
    hpHeader.setFillColor(sf::Color(120, 118, 110));
    hpHeader.setPosition({x + 230.f, kDividerY + 44.f});
    window.draw(hpHeader);

    sf::Text dmgHeader(font, "DMG", 16);
    dmgHeader.setFillColor(sf::Color(120, 118, 110));
    dmgHeader.setPosition({x + 310.f, kDividerY + 44.f});
    window.draw(dmgHeader);

    const int limbs = entity.getLimbCount();
    const int first = statsPage * kStatsRows;
    const int last = std::min(limbs, first + kStatsRows);

    float y = kStatsTop;

    for (int i = first; i < last; ++i)
    {
        const Limb& limb = entity.getLimb(i);

        sf::Text name(font, limb.getName(), 19);
        name.setFillColor(sf::Color(200, 198, 190));
        name.setPosition({x, y});
        window.draw(name);

        sf::Text hp(font, std::to_string(static_cast<int>(limb.getMaxHP())), 19);
        hp.setFillColor(sf::Color(200, 198, 190));
        hp.setPosition({x + 230.f, y});
        window.draw(hp);

        sf::Text dmg(font, std::to_string(static_cast<int>(limb.getDMG())), 19);
        dmg.setFillColor(sf::Color(160, 90, 90));
        dmg.setPosition({x + 310.f, y});
        window.draw(dmg);

        y += kStatsRowHeight;
    }

    if (pageCount() > 1)
    {
        sf::Text page(font,
                      "PAGE " + std::to_string(statsPage + 1) + " / " + std::to_string(pageCount()),
                      16);
        page.setFillColor(sf::Color(120, 118, 110));
        page.setPosition({x, kStatsTop + kStatsRows * kStatsRowHeight + 4.f});
        window.draw(page);
    }
}

void CodexState::drawItemStats(sf::RenderWindow& window, sf::Font& font,
                               const ItemEntry& item, float x) const
{
    float y = kStatsTop;

    auto row = [&](const std::string& label, const std::string& value)
    {
        sf::Text left(font, label, 19);
        left.setFillColor(sf::Color(120, 118, 110));
        left.setPosition({x, y});
        window.draw(left);

        sf::Text right(font, value, 19);
        right.setFillColor(sf::Color(200, 198, 190));
        right.setPosition({x + 260.f, y});
        window.draw(right);

        y += kStatsRowHeight;
    };

    switch (item.kind)
    {
        case ItemEntry::Kind::Weapon:
            row("DMG", number(item.damage));
            row("MISS", number(item.miss));
            break;

        case ItemEntry::Kind::Armor:
            row("DMG REDUCTION", number(item.reduction) + "%");
            break;

        case ItemEntry::Kind::Consumable:
            if (item.damage != 0.f)
                row("DMG", number(item.damage));
            if (item.healing != 0.f)
                row("HEAL", number(item.healing));
            if (item.armorBonus != 0.f)
                row("ARMOR", "+" + number(item.armorBonus));

            row("USE", (item.damage != 0.f || item.armorBonus != 0.f)
                ? "Battle only"
                : "Anywhere");
            break;
    }
}
