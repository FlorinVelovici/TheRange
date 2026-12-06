#include "fx/Particle.h"
#include <QHash>
#include <QPainter>
#include <QRadialGradient>
#include <QtMath>

namespace {
QPixmap glowPixmap(const QColor &c)
{
    static QHash<QRgb, QPixmap> cache;
    auto it = cache.find(c.rgb());
    if (it != cache.end())
        return *it;
    QPixmap p(32, 32);
    p.fill(Qt::transparent);
    QPainter painter(&p);
    painter.setRenderHint(QPainter::Antialiasing);
    QRadialGradient g(16, 16, 16);
    g.setColorAt(0.0, Qt::white);
    g.setColorAt(0.35, c);
    QColor edge = c;
    edge.setAlpha(0);
    g.setColorAt(1.0, edge);
    painter.setPen(Qt::NoPen);
    painter.setBrush(g);
    painter.drawEllipse(0, 0, 32, 32);
    return *cache.insert(c.rgb(), p);
}
} // namespace

Particle::Particle(QPointF center, QPointF velocity, const Spec &spec)
    : m_center(center), m_velocity(velocity), m_spec(spec)
{
    setSprite(glowPixmap(spec.color), {spec.size, spec.size});
    m_pos = m_center - QPointF(spec.size / 2, spec.size / 2);
}

void Particle::update(double dt, const Frame &)
{
    m_age += dt;
    const double t = m_age / m_spec.lifetime;
    if (t >= 1.0) {
        kill();
        return;
    }
    m_velocity *= qExp(-m_spec.drag * dt);
    m_velocity.ry() += m_spec.gravity * dt;
    m_center += m_velocity * dt;

    const double s = 1.0 + (m_spec.endScale - 1.0) * t;
    m_pose.scaleX = m_pose.scaleY = s;
    m_pose.offsetY = m_size.height() * (s - 1) / 2;   // keep centred (pose pivots at the bottom)
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);
    m_opacity = 1.0 - t * t;
}
