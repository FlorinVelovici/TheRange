#pragma once
#include <QRectF>
#include <QtGlobal>
#include <utility>
#include "core/Types.h"
#include "entities/Entity.h"
#include "fx/ProceduralAnim.h"

class Player : public Entity
{
public:
    // area: where the player may move
    explicit Player(QRectF area, int health = 5, double invulnTime = 1.2);

    void update(double dt, const Frame &frame) override;

    ShipType ship() const { return m_ship; }
    void setShip(ShipType t);
    void nextShip();
    void prevShip();

    QPointF velocity() const { return m_velocity; }
    bool steppedThisFrame() const { return m_anim.steppedThisFrame(); }

    // Weapon: the Game spawns the projectile when this is true.
    bool firedThisFrame() const { return m_fired; }
    QPointF muzzle() const;

    int health() const { return m_health; }
    int maxHealth() const { return m_maxHealth; }
    bool isInvulnerable() const { return m_invuln > 0; }
    void hurt();            // loses 1 health and blinks for a moment
    void loseHealth();      // loses 1 health without invulnerability (escaped enemy)
    void restoreHealth() { m_health = m_maxHealth; }
    void heal() { m_health = qMin(m_maxHealth, m_health + 1); }

    // Power-ups. The shield takes the next hit instead of you (not escapes).
    void giveShield(double seconds) { m_shield = seconds; }
    void giveRapid(double seconds) { m_rapid = seconds; }
    double shieldLeft() const { return m_shield; }
    double rapidLeft() const { return m_rapid; }
    bool takeShieldBreak() { return std::exchange(m_shieldBroke, false); }   // once per break

private:
    void clampToArea();

    QRectF m_area;
    QString m_frame;   // sprite shown now (walk frame)
    ShipType m_ship = ShipType::Speeder;
    QPointF m_velocity;
    ProceduralAnim m_anim;
    double m_cooldown = 0;
    bool m_fired = false;
    int m_maxHealth;
    int m_health;
    double m_invulnTime;
    double m_invuln = 0;
    double m_shield = 0;
    double m_rapid = 0;
    bool m_shieldBroke = false;
};
