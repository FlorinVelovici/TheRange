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
    // Piercing upgrade: enemies it may still go through, and the last one it
    // hit (so it doesn't hit the same one again on the next frame).
    void setPierce(int n) { m_pierce = n; }
    int pierce() const { return m_pierce; }
    void pierced(const void *enemy) { --m_pierce; m_lastHit = enemy; }
    const void *lastHit() const { return m_lastHit; }

private:
    ShipType m_from;
    QPointF m_velocity;
    bool m_inert = false;
    double m_age = 0;
    int m_pierce = 0;
    const void *m_lastHit = nullptr;
};
