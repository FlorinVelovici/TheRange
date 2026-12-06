#include "fx/Dust.h"
#include <QPainter>
#include <QRadialGradient>
#include "core/Balance.h"

namespace {
constexpr double kStartSize = 14.0;
constexpr double kEndSize = 38.0;

const QPixmap &puffPixmap()
{
    static const QPixmap pm = [] {
        QPixmap p(64, 64);
        p.fill(Qt::transparent);
        QPainter painter(&p);
        painter.setRenderHint(QPainter::Antialiasing);
        // Tinted to match the reddish ground of the background.
        QRadialGradient g(32, 32, 32);
        g.setColorAt(0.0, QColor(214, 150, 140, 170));
        g.setColorAt(0.6, QColor(190, 120, 120, 90));
        g.setColorAt(1.0, QColor(190, 120, 120, 0));
        painter.setBrush(g);
        painter.setPen(Qt::NoPen);
        painter.drawEllipse(0, 0, 64, 64);
        return p;
    }();
    return pm;
}
} // namespace

Dust::Dust(QPointF feet, QPointF drift) : m_center(feet), m_drift(drift)
{
    setSprite(puffPixmap(), {kStartSize, kStartSize});
    m_pos = m_center - QPointF(kStartSize / 2, kStartSize / 2);
}

void Dust::update(double dt, const Frame &)
{
    m_age += dt;
    const double t = m_age / Balance::kDustLifetime;
    if (t >= 1.0) {
        kill();
        return;
    }
    m_center += m_drift * dt;
    // Grow via the pose scale instead of re-scaling the pixmap every frame.
    const double s = (kStartSize + (kEndSize - kStartSize) * t) / kStartSize;
    m_pose.scaleX = m_pose.scaleY = s;
    m_pose.offsetY = kStartSize * (s - 1) / 2;   // pose scales from the bottom; keep it centred
    m_pos = m_center - QPointF(kStartSize / 2, kStartSize / 2);
    m_opacity = 1.0 - t * t;
}
