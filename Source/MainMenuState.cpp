#include "../Header/MainMenuState.h"
#include "../Header/Game.h"
#include "../Header/PlayState.h"
#include "../Header/CodexState.h"
#include "../Header/CreditsState.h"
#include <iostream>
#include <memory>

MainMenuState::MainMenuState(Game& game)
    : game(game)
    , title(game.getFont(), "THE DESCENT", 72)
{
    title.setOrigin(title.getLocalBounds().getCenter());
    title.setPosition({600.f, 160.f});

    if (!backgroundTexture.loadFromFile("../Sprite/Menu.jpg"))
        std::cerr << "Could not load ../Sprite/Menu.jpg\n";
    else
        // The sprite was built while the texture was still empty (0x0 rect),
        // so reset it now that the image is actually loaded.
        backgroundSprite.setTexture(backgroundTexture, true);

    if (!music.openFromFile("../sfx/Main Menu.mp3"))
        std::cerr << "Could not load ../sfx/Main Menu.mp3\n";
    else
    {
        music.setLooping(true);
        music.play();
    }
}

void MainMenuState::handleEvent(const sf::Event& event)
{
    auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;

    const int count = static_cast<int>(options.size());

    if (key->code == sf::Keyboard::Key::Down)
    {
        menuIndex = (menuIndex + 1) % count;
        game.getUiSounds().button();
    }
    else if (key->code == sf::Keyboard::Key::Up)
    {
        menuIndex = (menuIndex - 1 + count) % count;
        game.getUiSounds().button();
    }
    else if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space)
    {
        game.getUiSounds().select();
        confirmSelection();
    }
}

void MainMenuState::confirmSelection()
{
    if (menuIndex == 0) {
        // 1s fade to black, start the run while black, then 1s fade back in.
        // 'this' stays alive until the fade completes and changeState runs.
        game.fadeThroughBlack(1.f, [this]() {
            game.changeState(std::make_unique<PlayingState>(game, game.getPlayerTexture()));
        });
        return;
    }
    if (menuIndex == 1) {
        game.pushState(std::make_unique<CodexState>(game));
        return;
    }
    if (menuIndex == 2) {
        game.pushState(std::make_unique<CreditsState>(game));
        return;
    }
    game.quit();
}

void MainMenuState::update(float) {}

void MainMenuState::draw(sf::RenderWindow& window)
{
    window.clear(sf::Color(10, 10, 10));
    window.draw(backgroundSprite);
    window.draw(title);

    sf::Font& font = game.getFont();
    for (int i = 0; i < static_cast<int>(options.size()); ++i) {
        sf::Text label(font, options[i], 36);
        label.setOrigin(label.getLocalBounds().getCenter());
        label.setPosition({600.f, 380.f + i * 60.f});

        if (i == menuIndex) {
            label.setFillColor(sf::Color::Red);
            label.setStyle(sf::Text::Bold);
        } else {
            label.setFillColor(sf::Color(150, 150, 150));
        }
        window.draw(label);
    }
}