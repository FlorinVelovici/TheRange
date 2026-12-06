#include "entities/Player.h"
#include <QtMath>
#include "art/Art.h"
#include "core/Balance.h"
#include "core/Input.h"

Player::Player(QRectF area) : m_area(area)
{
    setShip(ShipType::Speeder);
    m_pos = {area.center().x() - m_size.width() / 2, area.bottom() - m_size.height() - 40};
    clampToArea();
}

void Player::setShip(ShipType t)
{
    // Ships have different sizes: keep the feet where they were.
    const bool placed = !m_size.isEmpty();
    const QPointF f = feet();
    m_ship = t;
    const auto stats = Balance::ship(t);
    setSprite(stats.sprite, stats.size);
    setShadow(!Art::get(stats.sprite).hasShadow);
    if (placed) {
        m_pos = f - QPointF(m_size.width() / 2, m_size.height());
        clampToArea();
    }
}

void Player::nextShip()
{
    setShip(static_cast<ShipType>((static_cast<int>(m_ship) + 1) % kShipTypeCount));
}

void Player::update(double dt, const Input &input)
{
    if (input.pressed(Action::SwitchShip))
        nextShip();

    QPointF dir((input.held(Action::Right) ? 1 : 0) - (input.held(Action::Left) ? 1 : 0),
                (input.held(Action::Down) ? 1 : 0) - (input.held(Action::Up) ? 1 : 0));

    // Diagonals would be ~41% faster without normalising.
    const double len = qSqrt(dir.x() * dir.x() + dir.y() * dir.y());
    if (len > 0)
        dir /= len;

    const double speed = Balance::ship(m_ship).speed;
    const QPointF before = m_pos;
    m_pos += dir * speed * dt;
    clampToArea();
    // Real velocity after clamping: pushing into a wall is not walking.
    m_velocity = dt > 0 ? (m_pos - before) / dt : QPointF();

    m_anim.update(dt, m_velocity, speed);
    m_pose = m_anim.pose();
    if (Art::get(Balance::ship(m_ship).sprite).facesLeft)
        m_pose.scaleX = -m_pose.scaleX;   // image drawn facing left: mirror it
}

void Player::clampToArea()
{
    m_pos.setX(qBound(m_area.left(), m_pos.x(), m_area.right() - m_size.width()));
    m_pos.setY(qBound(m_area.top(), m_pos.y(), m_area.bottom() - m_size.height()));
}
