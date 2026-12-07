#include "entities/PowerUp.h"
#include <QtMath>
#include "core/Balance.h"

PowerUp::PowerUp(PowerKind kind, QPointF center) : m_kind(kind), m_center(center)
{
    setSprite(PowerUps::sprite(kind), {84, 84});
    m_pos = m_center - QPointF(42, 42);
}

void PowerUp::update(double dt, const Frame &)
{
    m_t += dt;
    m_center.ry() += PowerUps::kFallSpeed * dt;
    m_center.rx() += 40 * qCos(m_t * 3) * dt;   // drifts a little, easy to see
    m_pos = m_center - QPointF(42, 42);
    const double s = 1.0 + 0.08 * qSin(m_t * 8);
    m_pose.scaleX = m_pose.scaleY = s;
    m_pose.offsetY = m_size.height() * (s - 1) / 2;
    if (m_pos.y() > Balance::kSceneHeight)
        kill();
}
