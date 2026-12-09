#include "systems/TouchControls.h"
#include <QtMath>
#include "core/Balance.h"

TouchControls::TouchControls()
{
    setSideRoom(0);
}

void TouchControls::setSideRoom(double room)
{
    m_side = room;
    if (!inSide()) {   // a row over the bottom right of the play field
        const double y = Balance::kSceneHeight - 120;
        m_buttons = {
            {Action::Speeder,   {1440, y}, 82},
            {Action::Bomber,    {1615, y}, 82},
            {Action::Destroyer, {1790, y}, 82},
            {Action::Nuke,      {1790, y - 190}, 66},
            {Action::Pause,     {Balance::kSceneWidth - 70, 150}, 46},
        };
        return;
    }
    // A column in the bar right of the play field, close to it (away from
    // the screen's edge, where an iPhone's camera can be), nothing covering
    // the game. The thumb rests low, so the characters sit at the bottom.
    const double r = qMin(82.0, (room - 24) / 2);
    const double x = Balance::kSceneWidth + 12 + r;
    const double step = 2 * r + 16;
    const double bottom = Balance::kSceneHeight - 110;
    const double nukeR = r * 0.8;
    m_buttons = {
        {Action::Speeder,   {x, bottom - 2 * step}, r},
        {Action::Bomber,    {x, bottom - step}, r},
        {Action::Destroyer, {x, bottom}, r},
        {Action::Nuke,      {x, bottom - 2 * step - r - 16 - nukeR}, nukeR},
        {Action::Pause,     {x, 90}, qMin(46.0, r * 0.6)},
    };
}

static bool isCharacter(Action a)
{
    return a == Action::Speeder || a == Action::Bomber || a == Action::Destroyer;
}

const TouchControls::Button *TouchControls::buttonAt(QPointF at) const
{
    // A little more room than drawn: thumbs are not precise. The reach of
    // neighbouring buttons overlaps, so the nearest one wins.
    const Button *best = nullptr;
    double bestDistance = 0;
    for (const Button &b : m_buttons) {
        const QPointF d = at - b.center;
        const double distance = qSqrt(d.x() * d.x() + d.y() * d.y());
        if (distance <= b.radius + 22 && (!best || distance < bestDistance)) {
            best = &b;
            bestDistance = distance;
        }
    }
    return best;
}

void TouchControls::begin(int id, QPointF at)
{
    ++m_version;
    if (const Button *b = buttonAt(at))
        m_fingers[id] = {false, b->action, at, at};
    else if (at.x() < Balance::kSceneWidth / 2)
        m_fingers[id] = {true, Action::Fire, at, at};
}

void TouchControls::move(int id, QPointF at)
{
    ++m_version;
    auto it = m_fingers.find(id);
    if (it == m_fingers.end())
        return;
    it->at = at;
    // A thumb sliding from one character button onto another switches.
    if (!it->stick && isCharacter(it->action))
        if (const Button *b = buttonAt(at); b && isCharacter(b->action))
            it->action = b->action;
}

void TouchControls::end(int id)
{
    ++m_version;
    auto it = m_fingers.find(id);
    if (it == m_fingers.end())
        return;
    if (!it->stick && !it->seen)   // down and up between two frames
        m_tapped.insert(it->action);
    m_fingers.erase(it);
}

QSet<Action> TouchControls::take()
{
    QSet<Action> out = held();
    out.unite(m_tapped);
    for (Action a : std::as_const(m_tapped))
        if (isCharacter(a))
            out.insert(Action::Fire);
    m_tapped.clear();
    for (Finger &f : m_fingers)
        f.seen = true;
    return out;
}

void TouchControls::clear()
{
    if (!m_fingers.isEmpty())
        ++m_version;
    m_fingers.clear();
    m_tapped.clear();
}

QSet<Action> TouchControls::held() const
{
    QSet<Action> out;
    for (const Finger &f : m_fingers) {
        if (!f.stick) {
            out.insert(f.action);
            if (isCharacter(f.action))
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
