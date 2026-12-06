#pragma once
#include <QRectF>
#include "core/Types.h"
#include "entities/Entity.h"
#include "fx/ProceduralAnim.h"

class Player : public Entity
{
public:
    explicit Player(QRectF area);   // area: where the player may move

    void update(double dt, const Input &input) override;

    ShipType ship() const { return m_ship; }
    void setShip(ShipType t);
    void nextShip();

    QPointF velocity() const { return m_velocity; }
    bool steppedThisFrame() const { return m_anim.steppedThisFrame(); }

private:
    void clampToArea();

    QRectF m_area;
    ShipType m_ship = ShipType::Speeder;
    QPointF m_velocity;
    ProceduralAnim m_anim;
};
