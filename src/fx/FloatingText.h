#pragma once
#include <QColor>
#include <QString>
#include "entities/Entity.h"

// "+25 x2" rising from where an enemy died, then fading out.
class FloatingText : public Entity
{
public:
    FloatingText(QPointF center, const QString &text, const QColor &color, int px = 34);
    void update(double dt, const Frame &frame) override;

private:
    QPointF m_center;
    double m_age = 0;
};
