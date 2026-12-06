#pragma once
#include "core/Types.h"
#include "entities/Entity.h"

class Projectile : public Entity
{
public:
    Projectile(ShipType from, QPointF center);

    void update(double dt, const Frame &frame) override;

    ShipType from() const { return m_from; }
    bool isInert() const { return m_inert; }   // after a ricochet: harmless
    void ricochet(double random01);            // bounce off and fade out

private:
    ShipType m_from;
    QPointF m_velocity;
    bool m_inert = false;
    double m_age = 0;
};
