#include "../Header/CreditsState.h"
#include "../Header/Game.h"

#include <algorithm>
#include <fstream>
#include <iostream>

namespace
{
    constexpr float kWidth = 1200.f;
    constexpr float kContentTop = 120.f;
    constexpr float kRowHeight = 26.f;
    constexpr int kVisibleRows = 23;
}

CreditsState::CreditsState(Game& game)
    : game(game)
    , title(game.getFont(), "CREDITS", 48)
    , body(game.getFont(), "", 20)
    , hint(game.getFont(), "UP/DOWN  scroll      ESC  back", 18)
{
    std::ifstream in("../Data_folder/credits.txt");
    if (!in)
    {
        lines.push_back("Could not load ../Data_folder/credits.txt");
        std::cerr << "Could not load ../Data_folder/credits.txt\n";
    }
    else
    {
        std::string line;
        while (std::getline(in, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            lines.push_back(line);
        }
    }

    title.setFillColor(sf::Color(190, 40, 40));
    title.setOrigin(title.getLocalBounds().getCenter());
    title.setPosition({kWidth / 2.f, 58.f});

    body.setFillColor(sf::Color(200, 198, 190));
    body.setPosition({220.f, kContentTop});

    hint.setFillColor(sf::Color(110, 110, 110));
    hint.setOrigin(hint.getLocalBounds().getCenter());
    hint.setPosition({kWidth / 2.f, 770.f});
}

int CreditsState::maxScroll() const
{
    return std::max(0, static_cast<int>(lines.size()) - kVisibleRows);
}

void CreditsState::handleEvent(const sf::Event& event)
{
    auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key)
        return;

    if (key->code == sf::Keyboard::Key::Up && scroll > 0)
    {
        --scroll;
        game.getUiSounds().button();
    }
    else if (key->code == sf::Keyboard::Key::Down && scroll < maxScroll())
    {
        ++scroll;
        game.getUiSounds().button();
    }
    else if (key->code == sf::Keyboard::Key::Escape)
    {
        game.getUiSounds().select();
        game.popState();
    }
}

void CreditsState::update(float)
{
}

void CreditsState::draw(sf::RenderWindow& window)
{
    window.clear(sf::Color(9, 9, 11));

    window.draw(title);

    const int first = scroll;
    const int last = std::min(static_cast<int>(lines.size()), first + kVisibleRows);

    std::string visible;
    for (int i = first; i < last; ++i)
    {
        visible += lines[i];
        if (i + 1 < last)
            visible += '\n';
    }
    body.setString(visible);
    window.draw(body);

    if (scroll > 0)
    {
        sf::Text up(game.getFont(), "^", 18);
        up.setFillColor(sf::Color(150, 40, 40));
        up.setPosition({1140.f, kContentTop});
        window.draw(up);
    }

    if (scroll < maxScroll())
    {
        sf::Text down(game.getFont(), "v", 18);
        down.setFillColor(sf::Color(150, 40, 40));
        down.setPosition({1140.f, kContentTop + kVisibleRows * kRowHeight - 22.f});
        window.draw(down);
    }

    window.draw(hint);
}
