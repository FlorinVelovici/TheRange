#pragma once
#include "entities/Entity.h"
#include "core/Types.h"

// An orb to be fired: by the boss, a shooter, or a falling meteor.
struct OrbShot
{
    QPointF from;
    QPointF velocity;
    ShipType color = ShipType::Speeder;
};

// An orb in the air. Slow enough to dodge; hurts the player on touch,
// unless the player is the character of its colour: then it is absorbed.
// A meteor is the same rule, drawn as a burning rock.
class EnemyShot : public Entity
{
public:
    EnemyShot(QPointF center, QPointF velocity, ShipType color, bool meteor = false);
    void update(double dt, const Frame &frame) override;
    QPointF velocity() const { return m_velocity; }
    ShipType color() const { return m_color; }   // the character that absorbs it
    bool meteor() const { return m_meteor; }

private:
    QPointF m_velocity;
    ShipType m_color;
    bool m_meteor;
};
