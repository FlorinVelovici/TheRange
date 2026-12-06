#include "entities/Nuke.h"
#include <QtMath>
#include "core/Balance.h"

Nuke::Nuke(QPointF center)
{
    setSprite("nemesisbullet", {170, 170});
    m_pos = center - QPointF(m_size.width() / 2, m_size.height() / 2);
}

void Nuke::update(double dt, const Frame &)
{
    m_t += dt;
    m_pos.ry() -= Balance::kNukeSpeed * dt;
    const double s = 1.0 + 0.08 * qSin(m_t * 18);   // throbs
    m_pose.scaleX = m_pose.scaleY = s;
    m_pose.offsetY = m_size.height() * (s - 1) / 2;
    if (bounds().bottom() < 0)
        kill();
}
