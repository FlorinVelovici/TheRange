#pragma once
#include <QColor>
#include <QRandomGenerator>

// Rewards for playing the game the way it is meant to be played: every
// kEveryChain kills in one unbroken combo drop a power-up.
enum class PowerKind { Shield, Rapid, Heal, Nuke };

namespace PowerUps {

constexpr int kEveryChain = 15;       // kills in one combo per drop
constexpr double kShieldTime = 12.0;  // s, or until it takes a hit
constexpr double kRapidTime = 8.0;    // s
constexpr double kRapidFactor = 0.5;  // cooldown multiplier while rapid
constexpr double kFallSpeed = 170.0;  // px/s

// Did the chain just pass a multiple of kEveryChain?
constexpr bool dropsAt(int chainBefore, int chainAfter)
{
    return chainAfter / kEveryChain > chainBefore / kEveryChain;
}

// What drops: a nuke charge is the best thing in the boss fight; a heal only
// when something is missing.
PowerKind pick(QRandomGenerator &rng, bool inFight, int health, int maxHealth);

const char *name(PowerKind k);    // "SHIELD", ...
const char *sprite(PowerKind k);  // art name
QColor color(PowerKind k);

} // namespace PowerUps
