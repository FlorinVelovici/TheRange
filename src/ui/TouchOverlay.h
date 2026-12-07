#pragma once
#include <QGraphicsItem>
#include "core/Types.h"

class TouchControls;

// Draws the TouchControls on top of the game (only on touch screens).
class TouchOverlay : public QGraphicsItem
{
public:
    explicit TouchOverlay(const TouchControls &controls);
    void setState(ShipType ship, bool nukeReady) { m_ship = ship; m_nukeReady = nukeReady; update(); }

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override;

private:
    const TouchControls &m_controls;
    ShipType m_ship = ShipType::Speeder;
    bool m_nukeReady = false;
};
