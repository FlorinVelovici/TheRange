#include "ui/OutlinedText.h"
#include <QPaintDevice>
#include <QPainter>
#include <QtMath>

void OutlinedText::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    const QTransform t = painter->deviceTransform();   // to screen pixels, pixel ratio included
    if (t.type() > QTransform::TxScale) {   // rotated or sheared: draw it directly
        QGraphicsSimpleTextItem::paint(painter, option, widget);
        return;
    }
    const double scale = t.m11();
    const QRectF bounds = boundingRect();
    const QString key = QString("%1|%2|%3|%4|%5|%6")
                            .arg(text(), brush().color().name(QColor::HexArgb), pen().color().name(QColor::HexArgb))
                            .arg(pen().widthF())
                            .arg(font().toString())
                            .arg(scale);
    if (key != m_key) {
        m_key = key;
        const QSize size(qCeil(bounds.width() * scale) + 2, qCeil(bounds.height() * scale) + 2);
        QPixmap pixmap(size);
        pixmap.fill(Qt::transparent);
        QPainter p(&pixmap);
        p.setRenderHints(painter->renderHints());
        p.translate(1, 1);
        p.scale(scale, scale);
        p.translate(-bounds.topLeft());
        QGraphicsSimpleTextItem::paint(&p, option, widget);
        p.end();
        m_pixmap = pixmap;
    }
    const QPoint at = t.map(bounds.topLeft()).toPoint() - QPoint(1, 1);
    painter->save();
    const double ratio = painter->device()->devicePixelRatio();
    painter->setWorldTransform(QTransform::fromScale(1 / ratio, 1 / ratio));   // draw in screen pixels
    painter->drawPixmap(at, m_pixmap);
    painter->restore();
}
