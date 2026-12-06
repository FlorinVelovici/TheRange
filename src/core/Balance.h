#pragma once
#include <QRectF>
#include <QSizeF>
#include "core/Types.h"

// Every tunable number of the game lives here, so balancing never means
// hunting through the code.
namespace Balance {

// The game is always simulated in this logical space and scaled to the screen.
constexpr double kSceneWidth  = 1920.0;
constexpr double kSceneHeight = 1080.0;

constexpr int    kTargetFps   = 60;
constexpr double kMaxFrameDt  = 0.05;   // seconds; avoids huge jumps after a stall

// Player movement area: the bottom part of the screen, like the original.
constexpr double kPlayerAreaTop = 620.0;
inline QRectF playerArea() { return {0.0, kPlayerAreaTop, kSceneWidth, kSceneHeight - kPlayerAreaTop}; }

struct ShipStats {
    const char *sprite;
    QSizeF size;        // on-screen size in scene units
    double speed;       // pixels per second
    bool shadow;        // false when the image already has one drawn in
    bool facesLeft;     // which way the original image looks
};

inline ShipStats ship(ShipType t)
{
    switch (t) {
    case ShipType::Speeder:   return {":/speeder.png",   {100, 100}, 720.0, true, false};
    case ShipType::Bomber:    return {":/bomber.png",    {170, 140}, 540.0, false, false};
    case ShipType::Destroyer: return {":/destroyer.png", {190, 190}, 420.0, true, true};
    }
    return {":/speeder.png", {100, 100}, 720.0, true, false};
}

// Dust puffs kicked up on each step.
constexpr double kDustLifetime = 0.45;   // seconds
constexpr int    kDustPerStep  = 2;

} // namespace Balance
