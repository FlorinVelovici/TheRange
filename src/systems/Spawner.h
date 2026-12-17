#pragma once
#include <QRandomGenerator>
#include <vector>
#include "core/Difficulty.h"
#include "core/Types.h"

// Decides when and where enemies appear. Pure logic with its own seeded
// random generator, so a run can be reproduced (and tested).
// With level mechanics (core/Level.h) some spawns are mechanic enemies,
// some of them in groups (a swarm, a generator with its escorts).
class Spawner
{
public:
    struct Spawn
    {
        EnemyKind kind;
        double x;          // centre, scene units
        double random01;   // for the movement pattern
        Trait trait = Trait::Plain;
        ShipType color = ShipType::Speeder;
        ShipType second = ShipType::Speeder;   // armoured: the core; shifter: the next colour
        double dy = 0;     // formations: how far above the first one
        int group = 0;     // escorts: the generator of the same group guards them; twins: the pair
    };

    Spawner(quint32 seed, const DifficultySettings &mode, unsigned mechanics = 0);

    std::vector<Spawn> update(double dt);

    double elapsed() const { return m_elapsed; }
    double interval() const;   // current seconds between spawns
    void setPace(double p) { m_pace = p; }   // endless: < 1 spawns faster

private:
    EnemyKind pickKind();
    // A mechanic enemy (or group) instead of a plain one; returns how many
    // spawns' worth of time it takes.
    double special(unsigned mechanic, std::vector<Spawn> &out);

    QRandomGenerator m_rng;
    DifficultySettings m_mode;
    unsigned m_mechanics;
    double m_elapsed = 0;
    double m_timer;
    double m_pace = 1.0;
    int m_groups = 0;
};
