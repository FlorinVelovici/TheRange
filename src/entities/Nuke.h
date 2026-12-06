#pragma once
#include "entities/Entity.h"

// The only thing that hurts the boss: big, slow, has to be aimed.
// Flies through minions without touching them.
class Nuke : public Entity
{
public:
    explicit Nuke(QPointF center);
    void update(double dt, const Frame &frame) override;

private:
    double m_t = 0;
};
