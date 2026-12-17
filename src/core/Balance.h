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
    case ShipType::Bomber:    return {"bomberbullet",    {48, 48},  950.0, 0.24};
    case ShipType::Destroyer: return {"destroyerbullet", {64, 64},  900.0, 0.30};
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
    case EnemyKind::Boss:   return {"nemesis", {320, 320}, 6, 1000};   // hp = nukes, set by the mode
    }
    return {"small", {84, 84}, 1, 10};
}

// Small: fast zig-zag.
constexpr double kSmallDown     = 230.0;
constexpr double kSmallSide     = 380.0;
constexpr double kSmallZigTime  = 0.5;    // seconds per leg
// Medium: sine wave, then a dive at the player.
constexpr double kMediumDown        = 130.0;
constexpr double kMediumWaveAmp     = 120.0;
constexpr double kMediumWaveHz      = 0.40;   // side speed peaks below the Bomber's: it can follow
constexpr double kMediumDiveSpeed   = 620.0;
constexpr double kMediumDiveMinTime = 1.4;
constexpr double kMediumDiveMaxTime = 3.0;
constexpr double kMediumDiveWarn    = 0.35;   // stops and shakes before diving: time to react
// Big: slow and straight, but tough.
constexpr double kBigDown = 75.0;

constexpr double kHitFlashTime = 0.12;

// ---- Mechanic enemies (core/Level.h) ------------------------------------------
// A neutral sprite tinted with the enemy's colour; hp and score of its own.
struct TraitStats {
    const char *sprite;
    double size;
    int hp;      // Armored: the shell's hp, plus 1 for the core
    int score;
};

inline TraitStats traitStats(Trait t, EnemyKind kind)
{
    switch (t) {
    case Trait::Plain:     break;
    case Trait::Swarmer:   return {"swarmer", 78, 1, 10};
    case Trait::Shifter:   return {"shifter", 112, 1, 20};
    case Trait::Shooter:   return {"shooter", 128, 2, 30};
    case Trait::Armored:   return {"armor", 150, 2, 45};
    case Trait::Splitter:  return {"splitter", 128, 2, 25};
    case Trait::Spawnling: return {"spawnling", 72, 1, 10};
    case Trait::Generator: return {"generator", 124, 2, 40};
    case Trait::Escort:    return {"escort", 104, 1, 20};
    case Trait::Phantom:   return {"phantom", 104, 1, 20};
    case Trait::Twin:      return {"twin", 100, 1, 30};
    }
    const EnemyStats e = enemy(kind);
    return {e.sprite, e.size.width(), e.hp, e.score};
}

// Linked pairs (world 6): two of different colours on one tether. Kill one
// and it only falls dormant: kill the other within the window and both die,
// with a bonus; miss it and the first one wakes up again.
constexpr double kTwinDown        = 120.0;   // px/s
constexpr double kTwinSway        = 140.0;
constexpr double kTwinHz          = 0.32;
constexpr double kTwinSpacing     = 220.0;   // between the two, at the start
constexpr double kTwinWindow      = 1.6;     // s to kill the other one
constexpr int    kTwinPairBonus   = 60;

constexpr double kSwarmDown       = 175.0;
constexpr double kSwarmSway       = 80.0;
constexpr double kSwarmHz         = 0.45;
constexpr int    kSwarmSize       = 5;
constexpr double kSwarmSpacing    = 92.0;
constexpr double kShifterDown     = 120.0;
constexpr double kShifterSway     = 160.0;
constexpr double kShifterHz       = 0.3;
constexpr double kShiftMinTime    = 1.8;    // s after it appears
constexpr double kShiftMaxTime    = 2.6;
constexpr double kShiftWarn       = 1.0;    // s of blinking the next colour first
constexpr double kShooterEnter    = 260.0;
constexpr double kShooterHoverMin = 170.0;  // y where it starts hovering
constexpr double kShooterHoverMax = 330.0;
constexpr double kShooterDrift    = 32.0;   // px/s down while hovering
constexpr double kShooterSway     = 220.0;
constexpr double kShooterHz       = 0.18;
constexpr double kShooterFirst    = 1.4;    // s after it starts hovering
constexpr double kShooterEvery    = 2.6;
constexpr double kShooterWindup   = 0.55;   // it glows before firing
constexpr double kShooterOrbSpeed = 380.0;
constexpr double kArmorDown       = 70.0;
constexpr double kSplitterDown    = 95.0;
constexpr double kSplitterSway    = 110.0;
constexpr double kSplitterHz      = 0.35;
constexpr double kSpawnlingDown   = 140.0;
constexpr double kSpawnlingSide   = 220.0;
constexpr double kGuardDown       = 80.0;   // generator and its escorts move together
constexpr double kEscortSpacing   = 170.0;
constexpr double kPhantomDown     = 115.0;
constexpr double kPhantomSway     = 140.0;
constexpr double kSpecialChance   = 0.45;   // a spawn is a mechanic enemy (if the level has any)

// ---- Hazards --------------------------------------------------------------------
constexpr double kWindPush        = 300.0;  // px/s at the peak of a gust
constexpr double kWindCalmMin     = 3.0;    // s between gusts
constexpr double kWindCalmMax     = 5.0;
constexpr double kWindWarn        = 1.3;    // s of arrows before it blows
constexpr double kWindGust        = 3.5;    // s a gust lasts (rises and falls)
constexpr double kHeatPerSecond   = 0.32;   // firing all the time fills it in about 3 s
constexpr double kHeatCool        = 0.30;   // per second, for every gun not firing
constexpr double kHeatCoolLocked  = 0.45;   // per second, while overheated
constexpr double kHeatRelease     = 0.35;   // an overheated gun works again below this
constexpr double kMeteorEveryMin  = 2.4;    // s
constexpr double kMeteorEveryMax  = 4.0;
constexpr double kMeteorSpeed     = 520.0;
constexpr double kLightRadius     = 480.0;  // darkness: colours show within this distance
constexpr double kRevealY         = 470.0;  // ... and below this line

// ---- Spawning ---------------------------------------------------------------
constexpr double kFirstSpawn     = 1.0;     // seconds
constexpr double kSpawnStart     = 1.4;     // seconds between spawns at the start
constexpr double kSpawnMin       = 0.7;     // ... after the ramp
constexpr double kSpawnRampTime  = 180.0;   // seconds to reach kSpawnMin
constexpr double kSpawnMargin    = 110.0;   // keep spawns away from the edges
// How often each kind appears depends on the mode: see core/Difficulty.h.

// ---- Boss (stage 3) ---------------------------------------------------------
constexpr double kBossWarningTime = 2.0;     // "BOSS INCOMING" before it enters
constexpr double kBossEnterSpeed  = 220.0;   // px/s while flying in from the top
constexpr double kBossStartY      = 250.0;   // centre y once it has arrived
// It loses you the game when its bottom edge reaches the player's area.
constexpr double kBossLimitY      = kPlayerAreaTop - 160.0;
constexpr double kBossMargin      = 230.0;   // keeps the sweep away from the edges
constexpr double kBossSweepSpeed  = 260.0;   // px/s, phase 1 and 2
constexpr double kBossRageSpeed   = 1.3;     // phase 3 multiplier
constexpr double kBossLegMin      = 1.2;     // seconds before it may turn around
constexpr double kBossLegMax      = 2.6;
constexpr double kBossWindup      = 0.6;     // glow before every attack: time to react
constexpr double kBossRecover     = 0.8;     // stands still after an attack: the moment to nuke it
constexpr int    kBossMaxMinions  = 6;       // no new summons while this many are alive
// A minion that gets past you costs no health in the fight: it pushes the
// boss closer to the line instead (fraction of the whole descent).
constexpr double kBossEscapePush  = 0.02;
constexpr double kBossOrbSpeed    = 430.0;
constexpr double kBossFanAngle    = 17.0;    // degrees between the 3 orbs of phase 3
constexpr double kBossSummonP1    = 2.6;     // seconds between minion groups
constexpr double kBossSummonP3    = 2.1;
constexpr double kBossAttackP2    = 2.4;     // seconds between attacks
constexpr double kBossAttackP3    = 1.9;
constexpr double kNukeSpeed       = 820.0;
constexpr int    kMaxNukes        = 2;       // stored at once
constexpr double kVictoryTime     = 3.0;     // seconds of explosion before the end screen
// Boss orbs come in the characters' colours: touching one of your own colour
// absorbs it (no damage) and charges the nuke, like a kill does per this many.
constexpr int kAbsorbsPerKill     = 5;
constexpr int kAbsorbScore        = 5;
constexpr double kPhaseBannerTime = 2.5;   // "PHASE 2" when the boss changes
constexpr int kWardenRing         = 14;     // level 2 boss: orbs per ring
constexpr double kWardenGap       = 26.0;   // degrees of the gap aimed at you
// The bosses of worlds 3-5 (entities/Boss.h, systems/BossPatterns.h).
// Later bosses take more nukes: their fights are longer.
inline int bossExtraNukes(int variant) { return variant >= 5 ? 4 : variant == 3 ? 1 : 0; }
constexpr double kSpiralTime      = 1.8;    // s a spiral keeps coming out
constexpr double kSpiralStep      = 0.11;   // s between its steps
constexpr double kSpiralTurn      = 14.0;   // degrees it turns per step
constexpr double kSpiralSpeed     = 250.0;  // px/s: slow, there are many
constexpr double kTwinOffset      = 140.0;  // Chroma's two emitters, from its centre
constexpr double kCrossfireDelay  = 0.45;   // s between Gemini's left and right mouth
constexpr double kCrossfireSpeed  = 360.0;  // px/s
constexpr double kWallSpeed       = 210.0;  // px/s, falling
constexpr double kWallSpacing     = 64.0;   // px between the orbs of a wall
constexpr double kWallGap         = 130.0;  // px of gap where two colours meet
constexpr double kSweepTime       = 1.0;    // s a beam takes to sweep across
constexpr double kSweepStep       = 0.05;   // s between its orbs
constexpr double kSweepSpeed      = 470.0;
constexpr double kLevelBannerTime = 3.0;
constexpr double kLevelClearTime  = 2.2;    // "LEVEL CLEAR" before the end screen
constexpr double kMechanicTipTime = 6.0;    // the tip about a level's new mechanic
constexpr double kWrongHintTime   = 2.0;    // s the "use the X" help stays up
constexpr double kEndlessRampTime = 150.0;  // s for endless to reach its hardest
constexpr double kEndlessMinPace  = 0.4;    // spawn interval x this at the hardest
constexpr double kEndlessMaxSpeedUp = 0.6;  // enemies up to 60% faster
constexpr double kEndInputLock = 1.0;   // s the end screen ignores Confirm
constexpr double kGameOverTime    = 2.0;

// Dust puffs kicked up on each step.
constexpr double kDustLifetime = 0.45;   // seconds
constexpr int    kDustPerStep  = 2;

} // namespace Balance
