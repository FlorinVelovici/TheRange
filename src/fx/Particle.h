#pragma once
#include <QColor>
#include "entities/Entity.h"

// A glowing dot for sparks and explosions: flies, slows down, shrinks, fades.
class Particle : public Entity
{
public:
    struct Spec
    {
        QColor color = Qt::white;
        double size = 16;          // start diameter
        double endScale = 0.2;     // size multiplier at the end
        double lifetime = 0.5;
        double drag = 3.0;         // 1/s
        double gravity = 0;        // px/s^2
        bool ring = false;         // an expanding shockwave instead of a dot
    };

    Particle(QPointF center, QPointF velocity, const Spec &spec);

    void update(double dt, const Frame &frame) override;

private:
    QPointF m_center;
    QPointF m_velocity;
    Spec m_spec;
    double m_age = 0;
};
