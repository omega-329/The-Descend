#include "../Header/VictoryState.h"
#include "../Header/Game.h"
#include "../Header/MainMenuState.h"

#include <iostream>
#include <utility>

VictoryState::VictoryState(Game& game, std::vector<std::string> survivors)
    : game(game)
    , survivors(std::move(survivors))
    , title(game.getFont(), "YOU SURVIVED", 80)
    , subtitle(game.getFont(), "", 26)
    , returnText(game.getFont(), "Return", 40)
    , quitText(game.getFont(), "Quit", 40)
{
    std::string names = "Survivors: ";
    for (std::size_t i = 0; i < this->survivors.size(); ++i)
    {
        if (i > 0)
            names += ", ";
        names += this->survivors[i];
    }

    if (this->survivors.empty())
        names = "No one made it out.";

    subtitle.setString(names);

    title.setFillColor(sf::Color(120, 210, 130));
    title.setStyle(sf::Text::Bold);
    title.setOrigin(title.getLocalBounds().getCenter());
    title.setPosition({600.f, 290.f});          // window is 1200x800

    subtitle.setFillColor(sf::Color(150, 175, 155));
    subtitle.setOrigin(subtitle.getLocalBounds().getCenter());
    subtitle.setPosition({600.f, 380.f});

    returnText.setOrigin(returnText.getLocalBounds().getCenter());
    returnText.setPosition({600.f, 480.f});

    quitText.setOrigin(quitText.getLocalBounds().getCenter());
    quitText.setPosition({600.f, 540.f});

    if (!victorySfx.openFromFile("../sfx/Party Win.mp3"))
        std::cerr << "Could not load ../sfx/Party Win.mp3\n";
    else
        victorySfx.play();
}

void VictoryState::update(float dt)
{
    if (inputDelay > 0.f)
        inputDelay -= dt;
}

void VictoryState::handleEvent(const sf::Event& event)
{
    if (inputDelay > 0.f) return;

    auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;

    if (key->code == sf::Keyboard::Key::Up || key->code == sf::Keyboard::Key::Down)
    {
        menuIndex = 1 - menuIndex;
        game.getUiSounds().button();
    }
    else if (key->code == sf::Keyboard::Key::Escape)
        confirmSelection();                     // same as "Return"
    else if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space)
    {
        game.getUiSounds().select();
        confirmSelection();
    }
}

void VictoryState::confirmSelection()
{
    if (menuIndex == 0)
    {
        game.changeState(std::make_unique<MainMenuState>(game));
        return;
    }

    game.quit();
}

void VictoryState::draw(sf::RenderWindow& window)
{
    window.clear(sf::Color(6, 20, 12));         // near-black green backdrop

    window.draw(title);
    window.draw(subtitle);

    returnText.setFillColor(menuIndex == 0 ? sf::Color(120, 210, 130) : sf::Color(140, 140, 140));
    returnText.setStyle(menuIndex == 0 ? sf::Text::Bold : sf::Text::Regular);
    quitText.setFillColor(menuIndex == 1 ? sf::Color(120, 210, 130) : sf::Color(140, 140, 140));
    quitText.setStyle(menuIndex == 1 ? sf::Text::Bold : sf::Text::Regular);

    window.draw(returnText);
    window.draw(quitText);
}
