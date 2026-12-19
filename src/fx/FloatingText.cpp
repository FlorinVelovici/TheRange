#include "fx/FloatingText.h"
#include <QFont>
#include <QFontMetrics>
#include <QHash>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

namespace {
constexpr double kLifetime = 0.9;

QPixmap render(const QString &text, const QColor &color, int px)
{
    static QHash<QString, QPixmap> cache;
    const QString key = QString("%1|%2|%3").arg(text).arg(color.rgba()).arg(px);
    if (auto it = cache.find(key); it != cache.end())
        return *it;
    // Scores make new texts all the time ("+120 x3"): keep only the recent
    // ones, or a long endless run keeps growing in memory.
    if (cache.size() >= 256)
        cache.clear();
    QFont f("sans-serif");
    f.setPixelSize(px);
    f.setBold(true);
    const QFontMetrics fm(f);
    QPixmap pm(fm.horizontalAdvance(text) + 12, fm.height() + 8);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath path;
    path.addText(6, 4 + fm.ascent(), f, text);
    p.setPen(QPen(QColor(20, 10, 30), 5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(path);
    p.fillPath(path, color);
    return *cache.insert(key, pm);
}
} // namespace

FloatingText::FloatingText(QPointF center, const QString &text, const QColor &color, int px)
    : m_center(center)
{
    const QPixmap pm = render(text, color, px);
    setSprite(pm, pm.size());
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);
}

void FloatingText::update(double dt, const Frame &)
{
    m_age += dt;
    const double t = m_age / kLifetime;
    if (t >= 1) {
        kill();
        return;
    }
    m_center.ry() -= 90 * dt * (1 - t);   // rises, slowing down
    // Pops in a bit bigger, then settles.
    const double s = t < 0.12 ? 1.0 + 0.4 * (1 - t / 0.12) : 1.0;
    m_pose.scaleX = m_pose.scaleY = s;
    m_pose.offsetY = m_size.height() * (s - 1) / 2;
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);
    m_opacity = t < 0.6 ? 1.0 : 1.0 - (t - 0.6) / 0.4;
}
