#pragma once
#include <QColor>
#include <QGraphicsItem>
#include <QPointF>
#include <vector>

// The tethers between linked pairs (world 6): a line from one to the other
// that runs from the first one's colour to the second's. While one of them
// is dormant the line flickers white and thins as the window runs out.
class Tethers : public QGraphicsItem
{
public:
    struct Link
    {
        QPointF a, b;
        QColor colorA, colorB;
        double dormant01 = 0;   // > 0: one of them is down; 1 just fell, 0 waking up
    };

    void setLinks(std::vector<Link> links, double time);

    QRectF boundingRect() const override { return m_bounds; }
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    std::vector<Link> m_links;
    double m_time = 0;
    QRectF m_bounds;
};
