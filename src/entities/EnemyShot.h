#pragma once
#include "entities/Entity.h"
#include "core/Types.h"

// An orb fired by the boss. Slow enough to dodge; hurts the player on touch,
// unless the player is the character of its colour: then it is absorbed.
class EnemyShot : public Entity
{
public:
    EnemyShot(QPointF center, QPointF velocity, ShipType color);
    void update(double dt, const Frame &frame) override;
    QPointF velocity() const { return m_velocity; }
    ShipType color() const { return m_color; }   // the character that absorbs it

private:
    QPointF m_velocity;
    ShipType m_color;
};
