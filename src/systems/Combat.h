#pragma once
#include <QColor>
#include <QPointF>
#include <QRandomGenerator>
#include <QString>
#include <vector>
#include "core/Difficulty.h"
#include "core/Types.h"
#include "systems/Combo.h"
#include "systems/ColorChain.h"

class World;
class Player;

struct Score
{
    int points = 0;
    int kills = 0;
    int ricochets = 0;
    int escaped = 0;
    int hurtByEnemies = 0;   // for balancing: what costs the player health
    int hurtByOrbs = 0;
    int absorbed = 0;
    int nukesFired = 0;
    int nukeHits = 0;
    Combo combo;
    ColorChain chain;
};

// What happened this frame that the Game reacts to (shake, flash, ...).
struct CombatEvents
{
    int nukeHits = 0;
    bool bossKilled = false;
    bool playerHit = false;
    // For sounds and floating score text.
    int kills = 0;
    int bigKills = 0;
    int hits = 0;        // damaged but not dead
    int ricochets = 0;
    int orbsDestroyed = 0;
    int absorbed = 0;    // orbs of the player's colour
    int chains = 0;      // colour chains completed
    int escaped = 0;
    std::vector<QPointF> escapedAt;   // where they left the screen
    // Ricochets off an enemy: who would have killed it (for a shielded
    // escort, the colour of its generator, which has to go first).
    struct WrongShot { QPointF at; ShipType needed; bool shielded = false; };
    std::vector<WrongShot> wrongShots;   // ricochets off an enemy: who would have killed it
    struct Popup { QPointF at; QString text; QColor color; };
    std::vector<Popup> popups;
    int shellsBroken = 0;
    int twinsDown = 0;   // linked pairs: one fell dormant, the other one is next
    int pairs = 0;       // linked pairs killed both in time
    struct Split { QPointF at; ShipType color; };
    std::vector<Split> splits;   // splitters killed: the Game spawns what they burst into
};

// Projectiles vs enemies (with the matching rule), enemies vs the player,
// and enemies that get past the bottom. Adds sparks/explosions to the world.
class Combat
{
public:
    Combat(quint32 seed, const DifficultySettings &mode) : m_rng(seed), m_mode(mode) {}

    // During the boss fight escaped minions don't cost health (see Balance).
    void setEscapesHurt(bool on) { m_escapesHurt = on; }
    // Upgrades.
    void setChainFactor(double f) { m_chainFactor = f; }
    void setForgiving(bool on) { m_forgiving = on; }

    CombatEvents resolve(World &world, Player &player, Score &score);
    void burst(World &world, QPointF at, const QColor &color, int count, double speed, double size);
    void ring(World &world, QPointF at, const QColor &color, double size, double endScale, double lifetime);

private:

    QRandomGenerator m_rng;
    DifficultySettings m_mode;
    bool m_escapesHurt = true;
    double m_chainFactor = 1.0;
    bool m_forgiving = false;
};
