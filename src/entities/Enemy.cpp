#include "entities/Enemy.h"
#include "core/Balance.h"
#include "core/Frame.h"
#include "art/Art.h"
#include "systems/Rules.h"

namespace {
quint64 nextSerial()
{
    static quint64 next = 0;
    return ++next;
}
} // namespace

Enemy::Enemy(EnemyKind kind, QPointF center, std::unique_ptr<MovementPattern> movement)
    : m_serial(nextSerial()), m_kind(kind), m_hp(Balance::enemy(kind).hp), m_center(center), m_movement(std::move(movement))
{
    const auto stats = Balance::enemy(kind);
    // Outlined in the colour of the character that destroys it.
    m_normal = kind == EnemyKind::Boss ? Art::get(stats.sprite).pixmap
                                       : Art::outlined(stats.sprite, shipColor(counterOf(kind)), stats.size.toSize());
    setSprite(m_normal, stats.size);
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
    // Flat white for the first half of the flash: reads as "hit" at a glance.
    const bool white = m_flash > Balance::kHitFlashTime / 2;
    if (white != m_white) {
        m_white = white;
        setSprite(white ? Art::whiteOf(m_normal) : m_normal, m_size);
    }
    const double pulse = 1.0 + 0.18 * (m_flash / Balance::kHitFlashTime);
    m_pose.scaleX = m_pose.scaleY = pulse;
    m_pose.offsetY = m_size.height() * (pulse - 1) / 2;
    m_pose.rotation = m_movement->tilt();
}
