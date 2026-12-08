#include "systems/TouchControls.h"
#include <QtMath>
#include "core/Balance.h"

TouchControls::TouchControls()
{
    const double y = Balance::kSceneHeight - 120;
    m_buttons = {
        {Action::Speeder,   {1440, y}, 82},
        {Action::Bomber,    {1615, y}, 82},
        {Action::Destroyer, {1790, y}, 82},
        {Action::Nuke,      {1790, y - 190}, 66},
        {Action::Pause,     {Balance::kSceneWidth - 70, 150}, 46},
    };
}

void TouchControls::begin(int id, QPointF at)
{
    ++m_version;
    for (const Button &b : m_buttons) {
        const QPointF d = at - b.center;
        // A little more room than drawn: thumbs are not precise.
        if (d.x() * d.x() + d.y() * d.y() <= (b.radius + 22) * (b.radius + 22)) {
            m_fingers[id] = {false, b.action, at, at};
            return;
        }
    }
    if (at.x() < Balance::kSceneWidth / 2)
        m_fingers[id] = {true, Action::Fire, at, at};
}

void TouchControls::move(int id, QPointF at)
{
    ++m_version;
    auto it = m_fingers.find(id);
    if (it != m_fingers.end())
        it->at = at;
}

void TouchControls::end(int id)
{
    ++m_version;
    m_fingers.remove(id);
}

void TouchControls::clear()
{
    if (!m_fingers.isEmpty())
        ++m_version;
    m_fingers.clear();
}

QSet<Action> TouchControls::held() const
{
    QSet<Action> out;
    for (const Finger &f : m_fingers) {
        if (!f.stick) {
            out.insert(f.action);
            if (f.action == Action::Speeder || f.action == Action::Bomber || f.action == Action::Destroyer)
                out.insert(Action::Fire);
            continue;
        }
        const QPointF d = f.at - f.origin;
        const double len = qSqrt(d.x() * d.x() + d.y() * d.y());
        if (len < kDeadZone)
            continue;
        const double x = d.x() / len, y = d.y() / len;
        if (x > kDiagonal)  out.insert(Action::Right);
        if (x < -kDiagonal) out.insert(Action::Left);
        if (y > kDiagonal)  out.insert(Action::Down);
        if (y < -kDiagonal) out.insert(Action::Up);
    }
    return out;
}

bool TouchControls::buttonDown(Action a) const
{
    for (const Finger &f : m_fingers)
        if (!f.stick && f.action == a)
            return true;
    return false;
}

bool TouchControls::stickActive() const
{
    for (const Finger &f : m_fingers)
        if (f.stick)
            return true;
    return false;
}

QPointF TouchControls::stickOrigin() const
{
    for (const Finger &f : m_fingers)
        if (f.stick)
            return f.origin;
    return {};
}

QPointF TouchControls::stickKnob() const
{
    for (const Finger &f : m_fingers) {
        if (!f.stick)
            continue;
        const QPointF d = f.at - f.origin;
        const double len = qSqrt(d.x() * d.x() + d.y() * d.y());
        return len > kStickRadius ? f.origin + d * (kStickRadius / len) : f.at;
    }
    return {};
}
