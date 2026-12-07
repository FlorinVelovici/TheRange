#include "core/Input.h"
#include <QKeySequence>
#include <QStringList>

Input::Input()
{
    m_bindings = {
        {Action::Left,       {Qt::Key_A, Qt::Key_Left}},
        {Action::Right,      {Qt::Key_D, Qt::Key_Right}},
        {Action::Up,         {Qt::Key_W, Qt::Key_Up}},
        {Action::Down,       {Qt::Key_S, Qt::Key_Down}},
        {Action::Fire,       {Qt::Key_Space}},
        {Action::SwitchShip, {Qt::Key_E}},              // next character
        {Action::PrevShip,   {Qt::Key_Q}},              // previous character
        {Action::Speeder,    {Qt::Key_1}},   // in the menu the same keys pick the mode
        {Action::Bomber,     {Qt::Key_2}},
        {Action::Destroyer,  {Qt::Key_3}},
        {Action::Nuke,       {Qt::Key_Shift}},
        {Action::Mute,       {Qt::Key_M}},
        {Action::Pause,      {Qt::Key_Escape, Qt::Key_P}},
        {Action::Confirm,    {Qt::Key_Return, Qt::Key_Enter, Qt::Key_Space}},
        {Action::Back,       {Qt::Key_Escape, Qt::Key_Backspace}},
        {Action::ModeEasy,   {Qt::Key_1}},
        {Action::ModeNormal, {Qt::Key_2}},
        {Action::ModeHard,   {Qt::Key_3}},
    };
}

void Input::keyDown(int key)
{
    if (!m_held.contains(key))
        m_pressedThisFrame.insert(key);
    m_held.insert(key);
}

void Input::keyUp(int key)
{
    m_held.remove(key);
}

void Input::endFrame()
{
    m_pressedThisFrame.clear();
}

void Input::clear()
{
    m_held.clear();
    m_pressedThisFrame.clear();
}

bool Input::held(Action a) const
{
    for (int key : m_bindings.value(a))
        if (m_held.contains(key))
            return true;
    return false;
}

bool Input::pressed(Action a) const
{
    for (int key : m_bindings.value(a))
        if (m_pressedThisFrame.contains(key))
            return true;
    return false;
}

QString Input::keysFor(Action a) const
{
    QStringList names;
    for (int key : m_bindings.value(a))
        names << QKeySequence(key).toString();
    return names.join(" / ");
}
