#include "fx/Tethers.h"
#include <QLinearGradient>
#include <QPainter>
#include <QtMath>

void Tethers::setLinks(std::vector<Link> links, double time)
{
    QRectF bounds;
    for (const auto &l : links)
        bounds |= QRectF(l.a, l.b).normalized().adjusted(-20, -20, 20, 20);
    if (links.empty() && m_links.empty())
        return;   // nothing to draw before or after: no repaint
    prepareGeometryChange();
    m_links = std::move(links);
    m_time = time;
    m_bounds = bounds;
    update();
}

void Tethers::paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *)
{
    p->setRenderHint(QPainter::Antialiasing);
    for (const auto &l : m_links) {
        QLinearGradient g(l.a, l.b);
        if (l.dormant01 > 0) {
            // Down: flickers white, faster and thinner as the time runs out.
            const bool on = qSin(m_time * (18 + 30 * (1 - l.dormant01))) > 0;
            const QColor white(255, 255, 255, on ? 230 : 120);
            g.setColorAt(0, white);
            g.setColorAt(1, white);
            p->setPen(QPen(QBrush(g), 3 + 7 * l.dormant01, Qt::SolidLine, Qt::RoundCap));
            p->drawLine(l.a, l.b);
            continue;
        }
        g.setColorAt(0, l.colorA);
        g.setColorAt(1, l.colorB);
        const double pulse = 0.5 + 0.5 * qSin(m_time * 6);
        p->setPen(QPen(QBrush(g), 6 + 2 * pulse, Qt::SolidLine, Qt::RoundCap));
        p->setOpacity(0.75);
        p->drawLine(l.a, l.b);
        p->setOpacity(1);
        p->setPen(QPen(QColor(255, 255, 255, 140 + int(80 * pulse)), 2, Qt::SolidLine, Qt::RoundCap));
        p->drawLine(l.a, l.b);
    }
}
