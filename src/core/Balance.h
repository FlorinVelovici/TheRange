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
    const char *sprite; // Art name
    QSizeF size;        // on-screen size in scene units
    double speed;       // pixels per second
};

inline ShipStats ship(ShipType t)
{
    switch (t) {
    case ShipType::Speeder:   return {"speeder",   {110, 110}, 720.0};
    case ShipType::Bomber:    return {"bomber",    {150, 150}, 540.0};
    case ShipType::Destroyer: return {"destroyer", {180, 180}, 420.0};
    }
    return {"speeder", {110, 110}, 720.0};
}

// ---- Player -----------------------------------------------------------------
// Health and invulnerability depend on the mode: see core/Difficulty.h.
constexpr double kHitboxScale   = 0.7;   // hitboxes are smaller than sprites: feels fair

struct WeaponStats {
    const char *sprite;
    QSizeF size;
    double speed;       // px/s, upwards
    double cooldown;    // seconds between shots
};

inline WeaponStats weapon(ShipType t)
{
    switch (t) {
    case ShipType::Speeder:   return {"speederbullet",   {40, 40}, 1300.0, 0.14};
    case ShipType::Bomber:    return {"bomberbullet",    {48, 48},  950.0, 0.30};
    case ShipType::Destroyer: return {"destroyerbullet", {64, 64},  800.0, 0.45};
    }
    return {"speederbullet", {40, 40}, 1300.0, 0.14};
}

constexpr double kRicochetLifetime = 0.35;   // a bounced bullet fades out

// ---- Enemies ------------------------------------------------------------------
struct EnemyStats {
    const char *sprite;
    QSizeF size;
    int hp;
    int score;
};

inline EnemyStats enemy(EnemyKind k)
{
    switch (k) {
    case EnemyKind::Small:  return {"small",   {84, 84},   1, 10};
    case EnemyKind::Medium: return {"medium",  {140, 140}, 2, 25};
    case EnemyKind::Big:    return {"big",     {180, 180}, 3, 50};
    case EnemyKind::Boss:   return {"nemesis", {320, 320}, 10, 500};
    }
    return {"small", {84, 84}, 1, 10};
}

// Small: fast zig-zag.
constexpr double kSmallDown     = 230.0;
constexpr double kSmallSide     = 380.0;
constexpr double kSmallZigTime  = 0.5;    // seconds per leg
// Medium: sine wave, then a dive at the player.
constexpr double kMediumDown        = 130.0;
constexpr double kMediumWaveAmp     = 150.0;
constexpr double kMediumWaveHz      = 0.55;
constexpr double kMediumDiveSpeed   = 620.0;
constexpr double kMediumDiveMinTime = 1.4;
constexpr double kMediumDiveMaxTime = 3.0;
// Big: slow and straight, but tough.
constexpr double kBigDown = 75.0;

constexpr double kHitFlashTime = 0.12;

// ---- Spawning ---------------------------------------------------------------
constexpr double kFirstSpawn     = 1.0;     // seconds
constexpr double kSpawnStart     = 1.4;     // seconds between spawns at the start
constexpr double kSpawnMin       = 0.5;     // ... after the ramp
constexpr double kSpawnRampTime  = 120.0;   // seconds to reach kSpawnMin
constexpr double kSpawnMargin    = 110.0;   // keep spawns away from the edges
// How often each kind appears depends on the mode: see core/Difficulty.h.

// Dust puffs kicked up on each step.
constexpr double kDustLifetime = 0.45;   // seconds
constexpr int    kDustPerStep  = 2;

} // namespace Balance
