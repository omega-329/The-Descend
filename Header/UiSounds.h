#ifndef OOP_UISOUNDS_H
#define OOP_UISOUNDS_H
#pragma once

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#include <optional>

// Short UI clicks shared by every menu state. One copy lives in Game, so the
// MP3s are loaded once instead of once per state.
class UiSounds
{
public:
    UiSounds();

    void button();   // cursor moved to another index
    void select();   // Enter/Space confirmed the highlighted button

private:
    sf::SoundBuffer m_buttonBuffer;
    sf::SoundBuffer m_selectBuffer;
    std::optional<sf::Sound> m_button;
    std::optional<sf::Sound> m_select;
};

#endif //OOP_UISOUNDS_H
