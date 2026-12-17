#include "movement/MovementPattern.h"
#include <QtMath>
#include "core/Balance.h"

void StraightDown::step(double dt, QPointF &center, QPointF)
{
    center.ry() += m_speed * dt;
}

ZigZag::ZigZag(double down, double side, double legTime, double minX, double maxX, int startDir)
    : m_down(down), m_side(side), m_legTime(legTime), m_minX(minX), m_maxX(maxX),
      m_dir(startDir >= 0 ? 1 : -1)
{
}

void ZigZag::step(double dt, QPointF &center, QPointF)
{
    m_t += dt;
    if (m_t >= m_legTime) {
        m_t -= m_legTime;
        m_dir = -m_dir;
    }
    center.rx() += m_dir * m_side * dt;
    if (center.x() < m_minX) {
        center.setX(m_minX);
        m_dir = 1;
        m_t = 0;
    } else if (center.x() > m_maxX) {
        center.setX(m_maxX);
        m_dir = -1;
        m_t = 0;
    }
    center.ry() += m_down * dt;
}

SineDive::SineDive(double down, double amplitude, double hz, double diveSpeed, double diveAfter,
                   double minX, double maxX)
    : m_down(down), m_amp(amplitude), m_hz(hz), m_diveSpeed(diveSpeed), m_diveAfter(diveAfter),
      m_minX(minX), m_maxX(maxX)
{
}

void SineDive::step(double dt, QPointF &center, QPointF playerCenter)
{
    if (!m_started) {
        // Keep the whole wave on screen.
        m_x0 = qBound(m_minX + m_amp, center.x(), m_maxX - m_amp);
        m_started = true;
    }

    if (m_warn > 0) {
        // Shakes on the spot: the dive is coming, along the locked direction.
        m_warn -= dt;
        m_t += dt;
        m_tilt = qSin(m_t * 60) * 12.0;
        if (m_warn <= 0)
            m_diving = true;
    } else if (!m_diving) {
        m_t += dt;
        const double phase = 2 * M_PI * m_hz * m_t;
        center.setX(m_x0 + m_amp * qSin(phase));
        center.ry() += m_down * dt;
        m_tilt = qCos(phase) * 10.0;   // leans with the wave

        // Dive only from above: diving at someone beside you is unfair.
        if (m_t >= m_diveAfter && center.y() < playerCenter.y() - 200) {
            const QPointF d = playerCenter - center;
            const double len = qSqrt(d.x() * d.x() + d.y() * d.y());
            m_diveDir = len > 0 ? d / len : QPointF(0, 1);
            m_warn = Balance::kMediumDiveWarn;
        }
    } else {
        center += m_diveDir * m_diveSpeed * dt;
        m_tilt = -m_diveDir.x() * 25.0;
    }
}

Sway::Sway(double down, double amplitude, double hz, double minX, double maxX, double phase)
    : m_down(down), m_amp(amplitude), m_hz(hz), m_minX(minX), m_maxX(maxX), m_phase(phase)
{
}

void Sway::step(double dt, QPointF &center, QPointF)
{
    if (!m_started) {
        m_x0 = qBound(m_minX + m_amp, center.x(), m_maxX - m_amp);
        m_started = true;
    }
    m_t += dt;
    const double phase = 2 * M_PI * m_hz * m_t + m_phase;
    center.setX(qBound(m_minX, m_x0 + m_amp * qSin(phase), m_maxX));
    center.ry() += m_down * dt;
    m_tilt = qCos(phase) * 8.0;
}

Hover::Hover(double enterSpeed, double hoverY, double drift, double amplitude, double hz, double minX, double maxX)
    : m_enter(enterSpeed), m_hoverY(hoverY), m_drift(drift), m_amp(amplitude), m_hz(hz), m_minX(minX), m_maxX(maxX)
{
}

void Hover::step(double dt, QPointF &center, QPointF)
{
    if (!m_hovering) {
        center.ry() += m_enter * dt;
        if (center.y() >= m_hoverY) {
            m_hovering = true;
            m_x0 = qBound(m_minX + m_amp, center.x(), m_maxX - m_amp);
        }
        m_tilt = 0;
        return;
    }
    m_t += dt;
    // Starts from where it is: the sway begins at its centre, moving.
    const double phase = 2 * M_PI * m_hz * m_t;
    const double target = m_x0 + m_amp * qSin(phase);
    center.setX(center.x() + (target - center.x()) * qMin(1.0, 3.0 * dt));
    center.ry() += m_drift * dt;
    m_tilt = qCos(phase) * 6.0;
}

std::unique_ptr<MovementPattern> makePattern(EnemyKind kind, double r, double speed, Trait trait)
{
    using namespace Balance;
    if (trait != Trait::Plain) {
        const double half = traitStats(trait, kind).size / 2;
        const double minX = half, maxX = kSceneWidth - half;
        switch (trait) {
        case Trait::Plain:
            break;
        case Trait::Swarmer:
            return std::make_unique<Sway>(kSwarmDown * speed, kSwarmSway, kSwarmHz * speed, minX, maxX);
        case Trait::Shifter:
            return std::make_unique<Sway>(kShifterDown * speed, kShifterSway * (0.6 + 0.4 * r), kShifterHz * speed,
                                          minX, maxX, r * 2 * M_PI);
        case Trait::Shooter:
            return std::make_unique<Hover>(kShooterEnter * speed, kShooterHoverMin + r * (kShooterHoverMax - kShooterHoverMin),
                                           kShooterDrift * speed, kShooterSway, kShooterHz * speed, minX, maxX);
        case Trait::Armored:
            return std::make_unique<StraightDown>(kArmorDown * speed);
        case Trait::Splitter:
            return std::make_unique<Sway>(kSplitterDown * speed, kSplitterSway, kSplitterHz * speed, minX, maxX, r * 2 * M_PI);
        case Trait::Spawnling:
            return std::make_unique<ZigZag>(kSpawnlingDown * speed, kSpawnlingSide * speed, kSmallZigTime / speed,
                                            minX, maxX, r < 0.5 ? -1 : 1);
        case Trait::Generator:
        case Trait::Escort:
            return std::make_unique<StraightDown>(kGuardDown * speed);
        case Trait::Twin:   // both of a pair get the same phase: they sway side by side
            return std::make_unique<Sway>(kTwinDown * speed, kTwinSway, kTwinHz * speed, minX, maxX, r * 2 * M_PI);
        case Trait::Phantom:
            return std::make_unique<Sway>(kPhantomDown * speed * (0.85 + 0.3 * r), kPhantomSway * r, 0.4 * speed,
                                          minX, maxX, r * 2 * M_PI);
        }
    }
    const double half = enemy(kind).size.width() / 2;
    const double minX = half, maxX = kSceneWidth - half;
    switch (kind) {
    case EnemyKind::Small:
        return std::make_unique<ZigZag>(kSmallDown * speed, kSmallSide * speed, kSmallZigTime / speed,
                                        minX, maxX, r < 0.5 ? -1 : 1);
    case EnemyKind::Medium:
        return std::make_unique<SineDive>(kMediumDown * speed, kMediumWaveAmp, kMediumWaveHz * speed,
                                          kMediumDiveSpeed * speed,
                                          (kMediumDiveMinTime + r * (kMediumDiveMaxTime - kMediumDiveMinTime)) / speed,
                                          minX, maxX);
    case EnemyKind::Big:
    case EnemyKind::Boss:
        return std::make_unique<StraightDown>(kBigDown * speed);
    }
    return std::make_unique<StraightDown>(kBigDown);
}
