#pragma once
#include <memory>
#include "core/Types.h"
#include "entities/Entity.h"
#include "movement/MovementPattern.h"

class Enemy : public Entity
{
public:
    Enemy(EnemyKind kind, QPointF center, std::unique_ptr<MovementPattern> movement);

    void update(double dt, const Frame &frame) override;

    EnemyKind kind() const { return m_kind; }
    int hp() const { return m_hp; }
    void damage(int amount);           // kills at 0 hp; flashes otherwise
    const MovementPattern &movement() const { return *m_movement; }
    QPointF velocity() const { return m_velocity; }

private:
    EnemyKind m_kind;
    int m_hp;
    QPointF m_center;
    std::unique_ptr<MovementPattern> m_movement;
    double m_flash = 0;
    QPixmap m_normal;
    bool m_white = false;
    QPointF m_velocity;
};
