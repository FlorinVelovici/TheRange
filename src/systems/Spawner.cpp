#include "systems/Spawner.h"
#include "core/Balance.h"
#include "core/Level.h"
#include "systems/Rules.h"

using namespace Balance;

Spawner::Spawner(quint32 seed, const DifficultySettings &mode, unsigned mechanics)
    : m_rng(seed), m_mode(mode), m_mechanics(mechanics), m_timer(kFirstSpawn)
{
}

double Spawner::interval() const
{
    const double t = qMin(1.0, m_elapsed / kSpawnRampTime);
    return (kSpawnStart + (kSpawnMin - kSpawnStart) * t) * m_mode.spawnInterval * m_pace;
}

EnemyKind Spawner::pickKind()
{
    const int roll = m_rng.bounded(m_mode.weightSmall + m_mode.weightMedium + m_mode.weightBig);
    if (roll < m_mode.weightSmall)
        return EnemyKind::Small;
    if (roll < m_mode.weightSmall + m_mode.weightMedium)
        return EnemyKind::Medium;
    return EnemyKind::Big;
}

double Spawner::special(unsigned mechanic, std::vector<Spawn> &out)
{
    const ShipType color = ShipType(m_rng.bounded(3));
    const ShipType other = m_rng.bounded(2) ? nextColor(color) : nextColor(nextColor(color));
    const double r = m_rng.generateDouble();
    switch (mechanic) {
    case MechSwarm: {
        // A V of one colour: switch once, sweep the line.
        const double w = kSwarmSpacing * 2 + kSwarmSway;
        const double x = w + kSpawnMargin + m_rng.generateDouble() * (kSceneWidth - 2 * (w + kSpawnMargin));
        for (int i = 0; i < kSwarmSize; ++i) {
            const int rank = (i + 1) / 2, side = i % 2 ? -1 : 1;
            out.push_back({EnemyKind::Small, x + side * rank * kSwarmSpacing, r, Trait::Swarmer, color, color,
                           rank * 70.0, 0});
        }
        return 2.5;
    }
    case MechEscort: {
        // A generator flanked by two escorts of the other colours.
        const int group = ++m_groups;
        const double x = kEscortSpacing + kSpawnMargin
                         + m_rng.generateDouble() * (kSceneWidth - 2 * (kEscortSpacing + kSpawnMargin));
        out.push_back({EnemyKind::Big, x, r, Trait::Generator, color, color, 0, group});
        out.push_back({EnemyKind::Small, x - kEscortSpacing, r, Trait::Escort, nextColor(color), color, 30, group});
        out.push_back({EnemyKind::Small, x + kEscortSpacing, r, Trait::Escort, nextColor(nextColor(color)), color, 30, group});
        return 2.6;
    }
    case MechLinked: {
        // Two of different colours on one tether, side by side.
        const int group = ++m_groups;
        const double half = Balance::kTwinSpacing / 2 + Balance::kTwinSway + kSpawnMargin;
        const double x = half + m_rng.generateDouble() * (kSceneWidth - 2 * half);
        out.push_back({EnemyKind::Small, x - kTwinSpacing / 2, r, Trait::Twin, color, other, 0, group});
        out.push_back({EnemyKind::Small, x + kTwinSpacing / 2, r, Trait::Twin, other, color, 0, group});
        return 2.0;
    }
    case MechShifter:
    case MechShooter:
    case MechArmor:
    case MechSplitter: {
        const Trait t = mechanic == MechShifter ? Trait::Shifter : mechanic == MechShooter ? Trait::Shooter
                      : mechanic == MechArmor   ? Trait::Armored : Trait::Splitter;
        const double x = kSpawnMargin + m_rng.generateDouble() * (kSceneWidth - 2 * kSpawnMargin);
        out.push_back({EnemyKind::Medium, x, r, t, color, other, 0, 0});
        return t == Trait::Splitter ? 2.2 : t == Trait::Armored ? 1.5 : 1.0;   // it brings more with it
    }
    default:
        return 0;
    }
}

std::vector<Spawner::Spawn> Spawner::update(double dt)
{
    std::vector<Spawn> out;
    m_elapsed += dt;
    m_timer -= dt;
    while (m_timer <= 0) {
        double cost = 1.0;
        const unsigned enemyMechs = m_mechanics & kEnemyMechanics;
        // Only levels with mechanics roll for them: the plain levels keep
        // exactly the waves they always had.
        if (enemyMechs && m_rng.generateDouble() < kSpecialChance) {
            std::vector<unsigned> choices;
            for (int i = 0; i < kMechanicCount; ++i)
                if (enemyMechs & (1u << i))
                    choices.push_back(1u << i);
            cost = special(choices[m_rng.bounded(int(choices.size()))], out);
        } else {
            const EnemyKind kind = pickKind();
            const double x = kSpawnMargin + m_rng.generateDouble() * (kSceneWidth - 2 * kSpawnMargin);
            Spawn s{kind, x, m_rng.generateDouble()};
            s.color = s.second = counterOf(kind);
            if (m_mechanics & MechDark) {   // the Void: ghosts of any colour
                s.trait = Trait::Phantom;
                s.color = s.second = ShipType(m_rng.bounded(3));
            }
            out.push_back(s);
        }
        m_timer += interval() * cost;
    }
    return out;
}
