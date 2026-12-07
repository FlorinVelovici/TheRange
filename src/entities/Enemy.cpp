#include "entities/Enemy.h"
#include "core/Balance.h"
#include "core/Frame.h"
#include "art/Art.h"
#include "systems/Rules.h"

Enemy::Enemy(EnemyKind kind, QPointF center, std::unique_ptr<MovementPattern> movement)
    : m_kind(kind), m_hp(Balance::enemy(kind).hp), m_center(center), m_movement(std::move(movement))
{
    const auto stats = Balance::enemy(kind);
    if (kind == EnemyKind::Boss)
        setSprite(stats.sprite, stats.size);
    else   // outlined in the colour of the character that destroys it
        setSprite(Art::outlined(stats.sprite, shipColor(counterOf(kind)), stats.size.toSize()), stats.size);
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);
}

void Enemy::damage(int amount)
{
    m_hp -= amount;
    if (m_hp <= 0)
        kill();
    else
        m_flash = Balance::kHitFlashTime;
}

void Enemy::update(double dt, const Frame &frame)
{
    const QPointF before = m_center;
    m_movement->step(dt, m_center, frame.playerCenter);
    m_velocity = dt > 0 ? (m_center - before) / dt : QPointF();
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);

    // Pose pivots at the bottom centre; lift by half the growth to stay centred.
    m_flash = qMax(0.0, m_flash - dt);
    const double pulse = 1.0 + 0.18 * (m_flash / Balance::kHitFlashTime);
    m_pose.scaleX = m_pose.scaleY = pulse;
    m_pose.offsetY = m_size.height() * (pulse - 1) / 2;
    m_pose.rotation = m_movement->tilt();
}
