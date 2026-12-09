#pragma once
#include <QHash>
#include <QPointF>
#include <QSet>
#include <vector>
#include "core/Input.h"

// On-screen controls for phones and tablets, as pure logic in scene
// coordinates: a floating stick on the left half, and buttons on the right.
// A character button switches to that character AND fires while held, so one
// thumb does what 1/2/3 + Space do on a keyboard. The Game turns held()
// into key presses, so the rest of the game does not know about touch.
class TouchControls
{
public:
    struct Button { Action action; QPointF center; double radius; };

    static constexpr double kStickRadius = 110;   // how far the knob can go
    static constexpr double kDeadZone    = 26;
    static constexpr double kDiagonal    = 0.38;  // share of the push that also counts sideways

    TouchControls();

    int version() const { return m_version; }   // changes whenever a finger does

    void begin(int id, QPointF at);
    void move(int id, QPointF at);
    void end(int id);
    void clear();

    QSet<Action> held() const;   // what the fingers on screen hold now
    // held(), plus the buttons tapped and let go since the last call: a tap
    // shorter than a frame still counts once. The game reads this each frame.
    QSet<Action> take();

    const std::vector<Button> &buttons() const { return m_buttons; }
    bool buttonDown(Action a) const;
    bool stickActive() const;
    QPointF stickOrigin() const;
    QPointF stickKnob() const;   // clamped to kStickRadius from the origin

private:
    struct Finger { bool stick = false; Action action = Action::Fire; QPointF origin, at; bool seen = false; };
    const Button *buttonAt(QPointF at) const;   // the nearest button within reach, or null
    QHash<int, Finger> m_fingers;
    QSet<Action> m_tapped;
    std::vector<Button> m_buttons;
    int m_version = 0;
};
