#pragma once
#include <QHash>
#include <QSet>
#include <QString>

// What the player can do, independent of which key does it.
enum class Action { Left, Right, Up, Down, Fire, SwitchShip, PrevShip, Speeder, Bomber, Destroyer, Nuke, Mute, Pause, Confirm, Back, ModeEasy, ModeNormal, ModeHard };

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

    bool held(Action a) const;      // true while any bound key is down
    bool pressed(Action a) const;   // true only in the frame the key went down

    // Human-readable bindings, used for the instructions text so it can
    // never disagree with what the game actually does.
    QString keysFor(Action a) const;

private:
    QHash<Action, QList<int>> m_bindings;
    QSet<int> m_held;
    QSet<int> m_pressedThisFrame;
};
