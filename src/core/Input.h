#pragma once
#include <QHash>
#include <QSet>
#include <QString>

// What the player can do, independent of which key does it.
enum class Action { Left, Right, Up, Down, Fire, SwitchShip, PrevShip, Speeder, Bomber, Destroyer, Nuke, Mute, Pause, Confirm, Back, ModeEasy, ModeNormal, ModeHard, Retry };

// Keeps the set of keys currently held, so movement is smooth and several keys
// work at once (no more one-step-per-keypress and no switch fallthrough).
class Input
{
public:
    Input();

    void keyDown(int key);   // call from keyPressEvent (ignore auto-repeat)
    void keyUp(int key);     // call from keyReleaseEvent
    void endFrame();         // clears the "pressed this frame" state
    void clear();            // e.g. when the window loses focus

    // Devices that are not a keyboard (touch screen, gamepad) report the
    // actions they hold each frame; newly held ones count as pressed.
    enum Device { Touch, Pad, kDeviceCount };
    void setDeviceActions(Device d, const QSet<Action> &held);

    bool held(Action a) const;      // true while any bound key is down
    bool pressed(Action a) const;   // true only in the frame the key went down

    // Human-readable bindings, used for the instructions text so it can
    // never disagree with what the game actually does.
    QString keysFor(Action a) const;
    int primaryKey(Action a) const;   // the first bound key (the Bot presses it)

    // Remapping (Settings screen). Only these actions can be changed; menus,
    // movement and 1/2/3 stay fixed so the game can never become unusable.
    static bool rebindable(Action a);
    static QList<Action> rebindableActions();
    static QString settingsKey(Action a);   // "fire", "nuke", ...
    QList<int> binding(Action a) const { return m_bindings.value(a); }
    // Puts `key` on `a`. A key already used by another remappable action is
    // swapped with it; one used by a fixed gameplay key is refused (false).
    bool rebind(Action a, int key);
    void resetBindings();

private:
    QHash<Action, QList<int>> m_bindings;
    QSet<int> m_held;
    QSet<int> m_pressedThisFrame;
    QSet<Action> m_deviceHeld[kDeviceCount];
    QSet<Action> m_devicePressed;
};
