#include "fx/ProceduralAnim.h"
#include <QtMath>

namespace {
// Frame-rate independent "move a towards b".
double approach(double a, double b, double rate, double dt)
{
    return b + (a - b) * qExp(-rate * dt);
}
} // namespace

void ProceduralAnim::update(double dt, QPointF velocity, double maxSpeed)
{
    const double speed = qSqrt(velocity.x() * velocity.x() + velocity.y() * velocity.y());
    const double speedRatio = maxSpeed > 0 ? qBound(0.0, speed / maxSpeed, 1.0) : 0.0;

    m_walkBlend = approach(m_walkBlend, speedRatio > 0.01 ? 1.0 : 0.0, m_p.response, dt);
    const double leanTarget = maxSpeed > 0 ? qBound(-1.0, velocity.x() / maxSpeed, 1.0) * m_p.maxLean : 0.0;
    m_lean = approach(m_lean, leanTarget, m_p.response, dt);

    // Turn around: only on clear horizontal movement, so moving straight
    // up/down keeps the last facing. The flip squeezes through 0 like a card.
    if (qAbs(velocity.x()) > maxSpeed * 0.05)
        m_facing = velocity.x() > 0 ? 1 : -1;
    const double turnStep = m_p.turnTime > 0 ? 2.0 * dt / m_p.turnTime : 2.0;
    if (m_flip < m_facing)
        m_flip = qMin(m_flip + turnStep, double(m_facing));
    else if (m_flip > m_facing)
        m_flip = qMax(m_flip - turnStep, double(m_facing));

    // Walk: advance the step phase only while moving, so the bob settles
    // instead of freezing mid-air when the player stops.
    m_stepped = false;
    if (speedRatio > 0.01) {
        const double before = m_walkPhase;
        m_walkPhase += dt * m_p.stepsPerSecond * (0.5 + 0.5 * speedRatio);
        m_stepped = qFloor(m_walkPhase) != qFloor(before);
    }
    // |sin| gives one hop per step; landing is when it touches 0.
    const double bob = -qAbs(qSin(m_walkPhase * M_PI)) * m_p.bobHeight * m_walkBlend;

    // Breathe: slow squash/stretch, faded out while walking.
    m_breathPhase += dt * m_p.breatheRate;
    const double breath = qSin(m_breathPhase * 2 * M_PI) * m_p.breatheAmount * (1.0 - m_walkBlend);

    m_pose.offsetY = bob;
    m_pose.rotation = m_lean;
    m_pose.scaleY = 1.0 + breath;
    m_pose.scaleX = (1.0 - breath * 0.5) * m_flip;
}
