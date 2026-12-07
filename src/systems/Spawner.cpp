#include "systems/Spawner.h"
#include "core/Balance.h"

using namespace Balance;

Spawner::Spawner(quint32 seed, const DifficultySettings &mode)
    : m_rng(seed), m_mode(mode), m_timer(kFirstSpawn)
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

std::vector<Spawner::Spawn> Spawner::update(double dt)
{
    std::vector<Spawn> out;
    m_elapsed += dt;
    m_timer -= dt;
    while (m_timer <= 0) {
        const EnemyKind kind = pickKind();
        const double x = kSpawnMargin + m_rng.generateDouble() * (kSceneWidth - 2 * kSpawnMargin);
        out.push_back({kind, x, m_rng.generateDouble()});
        m_timer += interval();
    }
    return out;
}
