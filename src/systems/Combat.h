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

// Projectiles vs enemies (with the matching rule), enemies vs the player,
// and enemies that get past the bottom. Adds sparks/explosions to the world.
class Combat
{
public:
    Combat(quint32 seed, const DifficultySettings &mode) : m_rng(seed), m_mode(mode) {}

    void resolve(World &world, Player &player, Score &score);

private:
    void burst(World &world, QPointF at, const QColor &color, int count, double speed, double size);

    QRandomGenerator m_rng;
    DifficultySettings m_mode;
};
