#include "systems/Hazards.h"
#include <QtMath>
#include "core/Balance.h"

using namespace Balance;

Wind::Wind(quint32 seed, double strength)
    : m_rng(seed), m_strength(strength), m_left(kWindCalmMin)
{
}

void Wind::update(double dt)
{
    m_left -= dt;
    if (m_phase == Phase::Gust)
        m_gustTime += dt;
    if (m_left > 0)
        return;
    switch (m_phase) {
    case Phase::Calm:
        m_phase = Phase::Warning;
        m_dir = m_rng.bounded(2) ? 1 : -1;
        m_left = kWindWarn;
        break;
    case Phase::Warning:
        m_phase = Phase::Gust;
        m_gustTime = 0;
        m_left = kWindGust;
        break;
    case Phase::Gust:
        m_phase = Phase::Calm;
        m_left = kWindCalmMin + m_rng.generateDouble() * (kWindCalmMax - kWindCalmMin);
        break;
    }
}

double Wind::push() const
{
    if (m_phase != Phase::Gust)
        return 0;
    // Rises and falls like a breath: never a sudden shove.
    const double t = qBound(0.0, m_gustTime / kWindGust, 1.0);
    return m_dir * m_strength * qSin(t * M_PI);
}

void Heat::update(double dt, ShipType current, bool firing)
{
    m_justLocked = false;
    for (int i = 0; i < 3; ++i) {
        const bool active = i == int(current) && firing && !m_locked[i];
        if (active) {
            m_heat[i] = qMin(1.0, m_heat[i] + kHeatPerSecond * dt);
            if (m_heat[i] >= 1.0) {
                m_locked[i] = true;
                m_justLocked = true;
            }
        } else {
            m_heat[i] = qMax(0.0, m_heat[i] - (m_locked[i] ? kHeatCoolLocked : kHeatCool) * dt);
            if (m_locked[i] && m_heat[i] <= kHeatRelease)
                m_locked[i] = false;
        }
    }
}

MeteorRain::MeteorRain(quint32 seed, double pace) : m_rng(seed), m_pace(pace) {}

std::vector<MeteorRain::Strike> MeteorRain::update(double dt)
{
    std::vector<Strike> out;
    m_timer -= dt;
    if (m_timer > 0)
        return out;
    m_timer = (kMeteorEveryMin + m_rng.generateDouble() * (kMeteorEveryMax - kMeteorEveryMin)) * m_pace;
    // Sometimes two at once, apart, in different colours: pick your side.
    const int count = m_rng.bounded(3) == 0 ? 2 : 1;
    const double first = kSpawnMargin + m_rng.generateDouble() * (kSceneWidth - 2 * kSpawnMargin);
    const ShipType color = ShipType(m_rng.bounded(3));
    out.push_back({first, color});
    if (count == 2) {
        double second = first + (first < kSceneWidth / 2 ? 1 : -1) * (300 + m_rng.generateDouble() * 400);
        second = qBound(kSpawnMargin, second, kSceneWidth - kSpawnMargin);
        out.push_back({second, nextColor(color)});
    }
    return out;
}

bool inLight(QPointF enemy, QPointF player, double radius)
{
    // Near the ground the dark thins out: nothing reaches it unseen.
    if (enemy.y() >= kRevealY)
        return true;
    const QPointF d = enemy - player;
    return d.x() * d.x() + d.y() * d.y() <= radius * radius;
}
