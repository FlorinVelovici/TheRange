#pragma once
#include <QGraphicsItem>
#include <QPixmap>

// Darkness: the scene goes dark except for a soft light around the player.
// The dark parts are plain fills; only the light (a pixmap at its real size)
// is an image. Moving the light repaints just the area around it, which
// keeps it cheap in the browser, where Qt draws on the CPU.
class Darkness : public QGraphicsItem
{
public:
    Darkness(QRectF scene, double lightRadius);

    void setCenter(QPointF center);

    QRectF boundingRect() const override { return m_scene; }
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

private:
    QRectF lightRect() const;

    QRectF m_scene;
    QPixmap m_light;   // the dark rim around the lit circle, transparent inside
    QPixmap m_scaled;  // m_light at the view's scale
    double m_radius;   // of the whole light pixmap
    QPointF m_center;
};
