#pragma once
#include <QRandomGenerator>
#include <vector>
#include "core/Difficulty.h"
#include "core/Types.h"

// Decides when and where enemies appear. Pure logic with its own seeded
// random generator, so a run can be reproduced (and tested).
class Spawner
{
public:
    struct Spawn
    {
        EnemyKind kind;
        double x;          // centre, scene units
        double random01;   // for the movement pattern
    };

    Spawner(quint32 seed, const DifficultySettings &mode);

    std::vector<Spawn> update(double dt);

    double elapsed() const { return m_elapsed; }
    double interval() const;   // current seconds between spawns

private:
    EnemyKind pickKind();

    QRandomGenerator m_rng;
    DifficultySettings m_mode;
    double m_elapsed = 0;
    double m_timer;
};
