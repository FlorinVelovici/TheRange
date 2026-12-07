#include "fx/Particle.h"
#include <QHash>
#include <QPainter>
#include <QPen>
#include <QRadialGradient>
#include <QtMath>

namespace {
// Drawn at its final size, so the line stays thin while it expands.
QPixmap ringPixmap(const QColor &c, int d)
{
    static QHash<QString, QPixmap> cache;
    const QString key = QString("%1@%2").arg(c.rgb()).arg(d);
    if (auto it = cache.find(key); it != cache.end())
        return *it;
    QPixmap p(d, d);
    p.fill(Qt::transparent);
    QPainter painter(&p);
    painter.setRenderHint(QPainter::Antialiasing);
    QColor soft = c;
    soft.setAlpha(110);
    const QPointF mid(d / 2.0, d / 2.0);
    const double r = d / 2.0 - 8;
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(soft, 12));
    painter.drawEllipse(mid, r, r);
    painter.setPen(QPen(c.lighter(150), 4));
    painter.drawEllipse(mid, r, r);
    return *cache.insert(key, p);
}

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
    if (spec.ring) {
        const double d = spec.size * spec.endScale;
        setSprite(ringPixmap(spec.color, qRound(d)), {d, d});
    } else {
        setSprite(glowPixmap(spec.color), {spec.size, spec.size});
    }
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);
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

    double s = 1.0 + (m_spec.endScale - 1.0) * t;
    if (m_spec.ring)
        s = (1.0 + (m_spec.endScale - 1.0) * (1 - (1 - t) * (1 - t))) / m_spec.endScale;   // fast, then slows
    m_pose.scaleX = m_pose.scaleY = s;
    m_pose.offsetY = m_size.height() * (s - 1) / 2;   // keep centred (pose pivots at the bottom)
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);
    m_opacity = 1.0 - t * t;
}
