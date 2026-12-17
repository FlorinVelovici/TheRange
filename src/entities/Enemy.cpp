#include "entities/Enemy.h"
#include <QtMath>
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

EnemySpec EnemySpec::plain(EnemyKind k)
{
    return {k, Trait::Plain, counterOf(k), counterOf(k)};
}

double Enemy::kShiftWarnTime()
{
    return Balance::kShiftWarn;
}

Enemy::Enemy(EnemyKind kind, QPointF center, std::unique_ptr<MovementPattern> movement)
    : Enemy(EnemySpec::plain(kind), center, std::move(movement))
{
}

Enemy::Enemy(const EnemySpec &spec, QPointF center, std::unique_ptr<MovementPattern> movement)
    : m_serial(nextSerial()), m_kind(spec.kind), m_trait(spec.trait), m_color(spec.color), m_second(spec.second),
      m_center(center), m_movement(std::move(movement))
{
    const auto stats = Balance::traitStats(m_trait, m_kind);
    m_art = stats.sprite;
    m_hp = stats.hp;
    m_score = stats.score;
    if (m_trait == Trait::Armored) {
        m_shell = stats.hp;   // the shell, then one more for the core
        m_hp = stats.hp + 1;
    }
    if (m_trait == Trait::Plain && m_kind == EnemyKind::Boss)
        m_color = ShipType::Speeder;   // never hurt by shots anyway (only Boss entities are real bosses)
    if (m_trait == Trait::Shifter)
        m_shiftIn = Balance::kShiftMinTime + 0.5 * (Balance::kShiftMaxTime - Balance::kShiftMinTime);
    if (m_trait == Trait::Shooter)
        m_fireTimer = Balance::kShooterFirst;
    const QSizeF size = m_trait == Trait::Plain ? Balance::enemy(m_kind).size : QSizeF(stats.size, stats.size);
    m_size = size;
    refreshSprite();
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);
}

Enemy::Hit Enemy::damage(int amount)
{
    Hit hit;
    m_hp -= amount;
    if (m_shell > 0) {
        m_shell = qMax(0, m_shell - amount);
        if (m_shell == 0) {   // the core shows, in its own colour
            hit.shellBroken = true;
            m_color = m_second;
        }
    }
    if (m_hp <= 0) {
        kill();
        hit.killed = true;
    } else {
        m_flash = Balance::kHitFlashTime;
    }
    return hit;
}

void Enemy::fallDormant(double seconds)
{
    m_dormant = m_dormantFor = seconds;
    m_flash = 0;
}

double Enemy::dormant01() const
{
    return m_dormantFor > 0 ? qBound(0.0, m_dormant / m_dormantFor, 1.0) : 0.0;
}

void Enemy::refreshSprite()
{
    // The look depends on the state: colour, shell, shield, hidden, blinking.
    const bool white = m_flash > Balance::kHitFlashTime / 2;
    const bool blink = shiftWarning() && qFloor(m_shiftIn * 8) % 2 == 0;
    const ShipType shown = blink ? m_second : m_color;
    const QString key = QString("%1%2%3%4%5%6%7%8").arg(int(shown)).arg(m_shell > 0).arg(m_shielded).arg(m_hidden)
                            .arg(white).arg(int(m_guardColor)).arg(Art::cacheTag()).arg(isDormant());
    if (key == m_spriteKey)
        return;
    m_spriteKey = key;
    const QSize size = m_size.toSize();
    QPixmap pm;
    if (m_hidden)
        pm = Art::silhouette(m_art, size);
    else if (m_trait == Trait::Plain)
        pm = Art::outlined(m_art, shipColor(shown), size);
    else if (m_trait == Trait::Armored && m_shell > 0)
        pm = Art::armored(shipColor(m_color), shipColor(m_second), int(m_color), int(m_second), size);
    else if (m_trait == Trait::Armored)
        pm = Art::tinted("armor_core", shipColor(m_color), size, int(m_color));
    else
        pm = Art::tinted(m_art, shipColor(shown), size, int(shown));
    if (m_shielded && !m_hidden)
        pm = Art::shielded(pm);
    if (isDormant())
        pm = Art::faded(pm, 0.3);
    setSprite(white ? Art::whiteOf(pm) : pm, m_size);
}

void Enemy::update(double dt, const Frame &frame)
{
    m_age += dt;
    m_windupStarted = false;
    m_woke = false;
    if (m_dormant > 0) {   // a linked pair: wakes up when the window closes
        m_dormant -= dt;
        if (m_dormant <= 0) {
            m_dormant = 0;
            m_woke = true;
            m_flash = Balance::kHitFlashTime;
        }
    }
    const QPointF before = m_center;
    if (m_movement)
        m_movement->step(dt, m_center, frame.playerCenter);
    m_velocity = dt > 0 ? (m_center - before) / dt : QPointF();
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);

    // Shifter: blinks the next colour, then takes it.
    if (m_shiftIn > 0) {
        m_shiftIn -= dt;
        if (m_shiftIn <= 0) {
            std::swap(m_color, m_second);   // `second` now remembers the old one
            m_shiftIn = 0;
        }
    }

    // Shooter: once hovering, glows, then fires an orb of its colour at you.
    if (m_trait == Trait::Shooter && m_center.y() > 90) {   // in the dark too: its orbs give it away
        if (m_windup > 0) {
            m_windup -= dt;
            if (m_windup <= 0) {
                QPointF d = frame.playerCenter - m_center;
                const double len = qSqrt(d.x() * d.x() + d.y() * d.y());
                d = len > 0 ? d / len : QPointF(0, 1);
                m_shots.push_back({m_center + d * m_size.width() * 0.4, d * Balance::kShooterOrbSpeed * m_orbSpeed, m_color});
            }
        } else {
            const auto *hover = dynamic_cast<const Hover *>(m_movement.get());
            if (!hover || hover->hovering())
                m_fireTimer -= dt;
            if (m_fireTimer <= 0 && m_center.y() < frame.playerCenter.y() - 250) {
                m_windup = Balance::kShooterWindup;
                m_windupStarted = true;
                m_fireTimer = Balance::kShooterEvery;
            }
        }
    }

    m_flash = qMax(0.0, m_flash - dt);
    refreshSprite();
    // Pose pivots at the bottom centre; lift by half the growth to stay centred.
    double pulse = 1.0 + 0.18 * (m_flash / Balance::kHitFlashTime);
    if (m_windup > 0)
        pulse += 0.08 * (1 + qSin(m_age * 40));
    m_pose.scaleX = m_pose.scaleY = pulse;
    m_pose.offsetY = m_size.height() * (pulse - 1) / 2;
    m_pose.rotation = m_movement ? m_movement->tilt() : 0;
}

std::unique_ptr<Enemy> makeEnemy(const EnemySpec &spec, QPointF center, double random01, double speed)
{
    auto e = std::make_unique<Enemy>(spec, center, makePattern(spec.kind, random01, speed, spec.trait));
    if (spec.trait == Trait::Shifter)
        e->setShiftIn((Balance::kShiftMinTime + random01 * (Balance::kShiftMaxTime - Balance::kShiftMinTime)) / speed
                      + Balance::kShiftWarn);
    e->setOrbSpeed(speed);
    return e;
}
