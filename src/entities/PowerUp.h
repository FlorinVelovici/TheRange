#pragma once
#include "entities/Entity.h"
#include "systems/PowerUps.h"

// A power-up falling slowly from where the combo kill happened. Touch it to
// take it; it is gone if it reaches the ground.
class PowerUp : public Entity
{
public:
    PowerUp(PowerKind kind, QPointF center);
    void update(double dt, const Frame &frame) override;
    PowerKind kind() const { return m_kind; }

private:
    PowerKind m_kind;
    QPointF m_center;
    double m_t = 0;
};
