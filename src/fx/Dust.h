#pragma once
#include "entities/Entity.h"

// A small puff of dust kicked up at the feet: drifts, grows and fades out.
class Dust : public Entity
{
public:
    Dust(QPointF feet, QPointF drift);

    void update(double dt, const Frame &frame) override;

private:
    QPointF m_center;
    QPointF m_drift;     // px/s
    double m_age = 0;
};
