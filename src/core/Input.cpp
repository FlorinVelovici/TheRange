#include "core/Input.h"
#include <QKeySequence>
#include <QStringList>

Input::Input()
{
    resetBindings();
}

void Input::resetBindings()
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
        {Action::Pause,      {Qt::Key_Escape, Qt::Key_P, Qt::Key_Back}},   // Back: Android
        {Action::Confirm,    {Qt::Key_Return, Qt::Key_Enter, Qt::Key_Space}},
        {Action::Back,       {Qt::Key_Escape, Qt::Key_Backspace, Qt::Key_Back}},
        {Action::ModeEasy,   {Qt::Key_1}},
        {Action::ModeNormal, {Qt::Key_2}},
        {Action::ModeHard,   {Qt::Key_3}},
        {Action::Retry,      {Qt::Key_R}},   // end screen and pause: play again at once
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
    m_devicePressed.clear();
}

void Input::clear()
{
    m_held.clear();
    m_pressedThisFrame.clear();
    m_devicePressed.clear();
    // Device actions still held stay held (they are re-read every frame) but
    // must be let go and pressed again to count as a new press.
}

void Input::setDeviceActions(Device d, const QSet<Action> &held)
{
    for (Action a : held)
        if (!m_deviceHeld[d].contains(a))
            m_devicePressed.insert(a);
    m_deviceHeld[d] = held;
}

bool Input::held(Action a) const
{
    for (const auto &device : m_deviceHeld)
        if (device.contains(a))
            return true;
    for (int key : m_bindings.value(a))
        if (m_held.contains(key))
            return true;
    return false;
}

bool Input::pressed(Action a) const
{
    if (m_devicePressed.contains(a))
        return true;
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

int Input::primaryKey(Action a) const
{
    const QList<int> keys = m_bindings.value(a);
    return keys.isEmpty() ? 0 : keys.front();
}

bool Input::rebindable(Action a)
{
    return rebindableActions().contains(a);
}

QList<Action> Input::rebindableActions()
{
    return {Action::Fire, Action::Nuke, Action::PrevShip, Action::SwitchShip};
}

QString Input::settingsKey(Action a)
{
    switch (a) {
    case Action::Fire:       return "fire";
    case Action::Nuke:       return "nuke";
    case Action::PrevShip:   return "previous";
    case Action::SwitchShip: return "next";
    default:                 return {};
    }
}

bool Input::rebind(Action a, int key)
{
    if (!rebindable(a) || key == 0)
        return false;
    // Fixed gameplay keys can't be taken: firing with P would pause too.
    for (Action fixed : {Action::Left, Action::Right, Action::Up, Action::Down, Action::Speeder,
                         Action::Bomber, Action::Destroyer, Action::Mute, Action::Retry, Action::Pause})
        if (m_bindings.value(fixed).contains(key))
            return false;
    const QList<int> old = m_bindings.value(a);
    for (Action other : rebindableActions())
        if (other != a && m_bindings.value(other).contains(key))
            m_bindings[other] = old;   // swap
    m_bindings[a] = {key};
    return true;
}
