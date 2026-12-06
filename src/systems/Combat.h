#pragma once
#include <QColor>
#include <QPointF>
#include <QRandomGenerator>
#include "core/Difficulty.h"

class World;
class Player;

struct Score
{
    int points = 0;
    int kills = 0;
    int ricochets = 0;
    int escaped = 0;
};

// What happened this frame that the Game reacts to (shake, flash, ...).
struct CombatEvents
{
    int nukeHits = 0;
    bool bossKilled = false;
    bool playerHit = false;
};

// Projectiles vs enemies (with the matching rule), enemies vs the player,
// and enemies that get past the bottom. Adds sparks/explosions to the world.
class Combat
{
public:
    Combat(quint32 seed, const DifficultySettings &mode) : m_rng(seed), m_mode(mode) {}

    CombatEvents resolve(World &world, Player &player, Score &score);
    void burst(World &world, QPointF at, const QColor &color, int count, double speed, double size);

private:

    QRandomGenerator m_rng;
    DifficultySettings m_mode;
};
