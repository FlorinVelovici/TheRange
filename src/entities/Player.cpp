#include "entities/Player.h"
#include <QtMath>
#include "art/Art.h"
#include "core/Balance.h"
#include "core/Frame.h"
#include "core/Input.h"
#include "systems/PowerUps.h"

Player::Player(QRectF area, int health, double invulnTime)
    : m_area(area), m_maxHealth(health), m_health(health), m_invulnTime(invulnTime)
{
    setShip(ShipType::Speeder);
    m_pos = {area.center().x() - m_size.width() / 2, area.bottom() - m_size.height() - 40};
    clampToArea();
}

void Player::setShip(ShipType t)
{
    // Characters have different sizes: keep the feet where they were.
    const bool placed = !m_size.isEmpty();
    const QPointF f = feet();
    m_ship = t;
    const auto stats = Balance::ship(t);
    setSprite(stats.sprite, stats.size);
    m_frame = stats.sprite;
    setShadow(!Art::get(stats.sprite).hasShadow);
    if (placed) {
        m_pos = f - QPointF(m_size.width() / 2, m_size.height());
        clampToArea();
    }
}

void Player::prevShip()
{
    setShip(static_cast<ShipType>((static_cast<int>(m_ship) + kShipTypeCount - 1) % kShipTypeCount));
}

void Player::nextShip()
{
    setShip(static_cast<ShipType>((static_cast<int>(m_ship) + 1) % kShipTypeCount));
}

QPointF Player::muzzle() const
{
    return {center().x(), m_pos.y() + m_size.height() * 0.2};
}

void Player::hurt()
{
    if (isInvulnerable())
        return;
    if (m_shield > 0) {   // the shield takes it, with a short safety window
        m_shield = 0;
        m_shieldBroke = true;
        m_invuln = 0.6;
        return;
    }
    loseHealth();
    m_invuln = m_invulnTime;
}

void Player::loseHealth()
{
    m_health = qMax(0, m_health - 1);
}

void Player::update(double dt, const Frame &frame)
{
    const Input &input = frame.input;
    if (input.pressed(Action::SwitchShip))
        nextShip();
    else if (input.pressed(Action::PrevShip))
        prevShip();
    else if (input.pressed(Action::Speeder) && m_ship != ShipType::Speeder)
        setShip(ShipType::Speeder);
    else if (input.pressed(Action::Bomber) && m_ship != ShipType::Bomber)
        setShip(ShipType::Bomber);
    else if (input.pressed(Action::Destroyer) && m_ship != ShipType::Destroyer)
        setShip(ShipType::Destroyer);

    QPointF dir((input.held(Action::Right) ? 1 : 0) - (input.held(Action::Left) ? 1 : 0),
                (input.held(Action::Down) ? 1 : 0) - (input.held(Action::Up) ? 1 : 0));

    // Diagonals would be ~41% faster without normalising.
    const double len = qSqrt(dir.x() * dir.x() + dir.y() * dir.y());
    if (len > 0)
        dir /= len;

    const double speed = Balance::ship(m_ship).speed * m_speedFactor;
    const QPointF before = m_pos;
    m_pos += (dir * speed + m_push) * dt;
    clampToArea();
    // Real velocity after clamping: pushing into a wall is not walking.
    m_velocity = dt > 0 ? (m_pos - before) / dt : QPointF();

    // Hold to keep firing at the character's rate.
    m_cooldown = qMax(0.0, m_cooldown - dt);
    m_shield = qMax(0.0, m_shield - dt);
    m_rapid = qMax(0.0, m_rapid - dt);
    m_fired = false;
    if (input.held(Action::Fire) && m_cooldown <= 0 && !m_fireLocked) {
        m_fired = true;
        m_cooldown = Balance::weapon(m_ship).cooldown * m_cooldownFactor
                     * (m_rapid > 0 ? PowerUps::kRapidFactor : 1.0);
    }

    m_anim.update(dt, m_velocity, speed);
    m_pose = m_anim.pose();
    // Drawn walk frames when the art has them; the bob stays, but smaller.
    const QString base = Balance::ship(m_ship).sprite;
    if (!Art::get(base).original) {
        const int f = m_anim.walkFrame();
        const QString name = f < 0 ? base : QString("%1@%2").arg(base).arg(f);
        if (name != m_frame) {
            setSprite(name, size());
            m_frame = name;
        }
        m_pose.offsetY *= 0.5;
    }
    if (Art::get(Balance::ship(m_ship).sprite).facesLeft)
        m_pose.scaleX = -m_pose.scaleX;   // image drawn facing left: mirror it

    // Blink while invulnerable.
    m_invuln = qMax(0.0, m_invuln - dt);
    m_opacity = (m_invuln > 0 && qFloor(m_invuln * 12) % 2 == 0) ? 0.3 : 1.0;
}

void Player::clampToArea()
{
    m_pos.setX(qBound(m_area.left(), m_pos.x(), m_area.right() - m_size.width()));
    m_pos.setY(qBound(m_area.top(), m_pos.y(), m_area.bottom() - m_size.height()));
}
