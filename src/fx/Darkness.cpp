#include "fx/Darkness.h"
#include <QPainter>
#include <QRegion>
#include <cmath>
#include <QRadialGradient>

namespace {
const QColor kDark(6, 2, 14, 215);
}

Darkness::Darkness(QRectF scene, double lightRadius)
    : m_scene(scene), m_radius(lightRadius * 1.25)
{
    const int size = int(std::ceil(m_radius * 2));
    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(kDark);
    QPainter p(&image);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    QRadialGradient g(QPointF(size / 2.0, size / 2.0), m_radius);
    g.setColorAt(0, QColor(6, 2, 14, 0));
    g.setColorAt(0.68, QColor(6, 2, 14, 0));
    g.setColorAt(0.85, QColor(6, 2, 14, 120));
    g.setColorAt(1, kDark);
    p.setBrush(g);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(size / 2.0, size / 2.0), m_radius, m_radius);
    p.end();
    m_light = QPixmap::fromImage(image);
    m_center = scene.center();
}

QRectF Darkness::lightRect() const
{
    return {m_center.x() - m_radius, m_center.y() - m_radius, m_radius * 2, m_radius * 2};
}

void Darkness::setCenter(QPointF center)
{
    if (qAbs(center.x() - m_center.x()) < 0.5 && qAbs(center.y() - m_center.y()) < 0.5)
        return;
    const QRectF before = lightRect();
    m_center = center;
    update(before.united(lightRect()).adjusted(-3, -3, 3, 3));   // only where the light was and is now (+ rounding)
}

void Darkness::paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *)
{
    // Scene to real screen pixels: the view's scale and the pixel ratio (the
    // browser draws at a lower ratio on slow computers).
    const QTransform t = painter->deviceTransform();
    if (t.type() > QTransform::TxScale) {   // not expected; the slow but simple way
        const QRectF l = lightRect();
        painter->setClipRegion(QRegion(m_scene.toAlignedRect()).subtracted(QRegion(l.toAlignedRect())));
        painter->fillRect(m_scene, kDark);
        painter->setClipping(false);
        painter->drawPixmap(l.topLeft(), m_light);
        return;
    }
    // Drawn in screen pixels: the light pixmap scaled once for this view, not
    // every frame (a scaled draw of a pixmap this big is the slow path when Qt
    // draws on the CPU, as in the browser).
    const int size = qMax(1, qRound(m_light.width() * t.m11()));
    if (m_scaled.width() != size)
        m_scaled = m_light.scaled(size, size, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    const QPoint at = t.map(lightRect().topLeft()).toPoint();
    const QRect l(at, QSize(size, size));
    const QRect s = t.mapRect(m_scene).toAlignedRect();
    painter->save();
    const double ratio = painter->device()->devicePixelRatio();
    painter->setWorldTransform(QTransform::fromScale(1 / ratio, 1 / ratio));   // draw in screen pixels
    painter->fillRect(QRect(s.left(), s.top(), s.width(), qMax(0, l.top() - s.top())), kDark);
    painter->fillRect(QRect(s.left(), l.bottom() + 1, s.width(), qMax(0, s.bottom() - l.bottom())), kDark);
    painter->fillRect(QRect(s.left(), l.top(), qMax(0, l.left() - s.left()), l.height()), kDark);
    painter->fillRect(QRect(l.right() + 1, l.top(), qMax(0, s.right() - l.right()), l.height()), kDark);
    painter->drawPixmap(l.topLeft(), m_scaled);
    painter->restore();
}
