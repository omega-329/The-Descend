#include "../Header/UiSounds.h"

#include <iostream>

UiSounds::UiSounds()
{
    if (!m_buttonBuffer.loadFromFile("../sfx/Button.mp3"))
        std::cerr << "Could not load ../sfx/Button.mp3\n";
    else
        m_button.emplace(m_buttonBuffer);

    if (!m_selectBuffer.loadFromFile("../sfx/Select.mp3"))
        std::cerr << "Could not load ../sfx/Select.mp3\n";
    else
        m_select.emplace(m_selectBuffer);
}

void UiSounds::button()
{
    if (m_button)
        m_button->play();
}

void UiSounds::select()
{
    if (m_select)
        m_select->play();
}
