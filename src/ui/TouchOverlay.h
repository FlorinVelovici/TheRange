#pragma once
#include <QGraphicsItem>
#include "core/Types.h"

class TouchControls;

// Draws the TouchControls on top of the game (only on touch screens).
class TouchOverlay : public QGraphicsItem
{
public:
    explicit TouchOverlay(const TouchControls &controls);
    // Repaints only when something it shows has changed (a full-screen item
    // repainted every frame would cost a whole-screen redraw in the browser).
    void setState(ShipType ship, bool nukeReady, int touchVersion)
    {
        if (ship == m_ship && nukeReady == m_nukeReady && touchVersion == m_version)
            return;
        m_ship = ship;
        m_nukeReady = nukeReady;
        m_version = touchVersion;
        update();
    }

    // The buttons moved (TouchControls::setSideRoom).
    void relayout() { prepareGeometryChange(); update(); }

    QRectF boundingRect() const override;
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override;
    // Draws the controls. Buttons in the side bars are drawn by the view on
    // top of its letterbox bars (Game::drawForeground), not by paint().
    void paintControls(QPainter *painter) const;

private:
    const TouchControls &m_controls;
    ShipType m_ship = ShipType::Speeder;
    bool m_nukeReady = false;
    int m_version = -1;
};
