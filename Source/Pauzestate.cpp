#include "../Header/Pauzestate.h"
#include "../Header/Game.h"
#include "../Header/MainMenuState.h"
#include "../Header/PlayState.h"

#include <memory>

namespace
{
    constexpr float kFadeDuration = 1.f;
}

PauseMenuState::PauseMenuState(Game& game, sf::Font& font, sf::Music& pausedMusic)
    : game(game)
    , pausedMusic(pausedMusic)
    , title(font, "PAUSED", 64)
    , resumeText(font, "Resume", 36)
    , restrategizeText(font, "Restrategize", 36)
    , resignText(font, "Resign", 36)
{
    // Freeze whatever was playing underneath until the player resumes.
    pausedMusic.pause();

    title.setFillColor(sf::Color(190, 40, 40));
    title.setStyle(sf::Text::Bold);
    title.setOrigin(title.getLocalBounds().getCenter());
    title.setPosition({600.f, 240.f});

    resumeText.setOrigin(resumeText.getLocalBounds().getCenter());
    resumeText.setPosition({600.f, 380.f});

    restrategizeText.setOrigin(restrategizeText.getLocalBounds().getCenter());
    restrategizeText.setPosition({600.f, 450.f});

    resignText.setOrigin(resignText.getLocalBounds().getCenter());
    resignText.setPosition({600.f, 520.f});
}

void PauseMenuState::handleEvent(const sf::Event& event)
{
    auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key)
        return;

    if (key->code == sf::Keyboard::Key::Up)
    {
        menuIndex = (menuIndex + 2) % 3;
        game.getUiSounds().button();
    }
    else if (key->code == sf::Keyboard::Key::Down)
    {
        menuIndex = (menuIndex + 1) % 3;
        game.getUiSounds().button();
    }
    else if (key->code == sf::Keyboard::Key::Enter ||
             key->code == sf::Keyboard::Key::Space ||
             key->code == sf::Keyboard::Key::Escape)
    {
        game.getUiSounds().select();
        confirmSelection();
    }
}

void PauseMenuState::confirmSelection()
{
    switch (menuIndex)
    {
        case 0:  // Resume instantly: restore the state and music underneath.
            pausedMusic.play();
            game.popState();
            return;                  // pop is applied at a safe point in run()

        case 1:  // Restrategize: fresh run, same as Retry.
            game.fadeThroughBlack(kFadeDuration, [this]() {
                game.changeState(std::make_unique<PlayingState>(game, game.getPlayerTexture()));
            });
            break;

        case 2:  // Resign: back to the main menu.
            game.fadeThroughBlack(kFadeDuration, [this]() {
                game.changeState(std::make_unique<MainMenuState>(game));
            });
            break;

        default:
            break;
    }
}

void PauseMenuState::update(float)
{
}

void PauseMenuState::draw(sf::RenderWindow& window)
{
    window.clear(sf::Color(8, 8, 10));

    window.draw(title);

    auto style = [](sf::Text& text, bool selected)
    {
        text.setFillColor(selected ? sf::Color(120, 210, 130)
                                   : sf::Color(140, 140, 140));
        text.setStyle(selected ? sf::Text::Bold : sf::Text::Regular);
    };

    style(resumeText, menuIndex == 0);
    style(restrategizeText, menuIndex == 1);
    style(resignText, menuIndex == 2);

    window.draw(resumeText);
    window.draw(restrategizeText);
    window.draw(resignText);
}
