#pragma once
#include "entities/Entity.h"

// An orb fired by the boss. Slow enough to dodge; hurts the player on touch.
class EnemyShot : public Entity
{
public:
    EnemyShot(QPointF center, QPointF velocity);
    void update(double dt, const Frame &frame) override;
    QPointF velocity() const { return m_velocity; }

private:
    QPointF m_velocity;
};
