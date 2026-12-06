#pragma once
#include <QPointF>

class Input;

// What an entity may look at while updating.
struct Frame
{
    const Input &input;
    QPointF playerCenter;
};
