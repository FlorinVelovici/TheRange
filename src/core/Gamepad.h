#pragma once
#include <QSet>
#include <QString>
#include <array>
#include "core/Input.h"

// A game controller, read once per frame. Qt 6 has no gamepad module, so:
// in the browser the HTML5 Gamepad API, on Linux the joystick device
// (/dev/input/js*), elsewhere nothing. Buttons follow the "standard" layout
// (A B X Y, LB RB LT RT, Back Start, -, -, D-pad up down left right).
struct PadState
{
    std::array<bool, 16> buttons{};
    double x = 0, y = 0;   // left stick, -1..1
    bool connected = false;
};

// What the controller does: the left stick or D-pad moves; X, B, Y are the
// Speeder, Bomber and Destroyer (the closest face-button colours) and fire
// while held, like the touch buttons; A fires and confirms, B goes back in
// menus, LB / RB switch, a trigger is the nuke, Start pauses.
QSet<Action> padActions(const PadState &pad);

class Gamepad
{
public:
    Gamepad();
    ~Gamepad();
    Gamepad(const Gamepad &) = delete;
    Gamepad &operator=(const Gamepad &) = delete;

    PadState poll();   // call once per frame

private:
    struct Impl;
    [[maybe_unused]] Impl *d;   // unused where the browser keeps the state
};
