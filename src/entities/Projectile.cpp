#include "entities/Projectile.h"
#include "core/Balance.h"

Projectile::Projectile(ShipType from, QPointF center) : m_from(from)
{
    const auto w = Balance::weapon(from);
    setSprite(w.sprite, w.size);
    m_pos = center - QPointF(m_size.width() / 2, m_size.height() / 2);
    m_velocity = {0, -w.speed};
}

void Projectile::ricochet(double r)
{
    if (m_inert)
        return;
    m_inert = true;
    m_age = 0;
    // Bounce back down and away to one side.
    const double side = (r < 0.5 ? -1 : 1) * (250 + 250 * r);
    m_velocity = {side, qAbs(m_velocity.y()) * 0.35};
}

void Projectile::update(double dt, const Frame &)
{
    m_pos += m_velocity * dt;
    if (m_inert) {
        m_age += dt;
        m_velocity.ry() += 1400 * dt;   // falls
        m_pose.rotation += 900 * dt;    // tumbles
        m_opacity = qMax(0.0, 1.0 - m_age / Balance::kRicochetLifetime);
        if (m_age >= Balance::kRicochetLifetime)
            kill();
    }
    if (bounds().bottom() < 0 || m_pos.y() > Balance::kSceneHeight)
        kill();
}
