#pragma once
#include <memory>
#include <utility>
#include <vector>
#include "core/Types.h"
#include "entities/Entity.h"
#include "entities/EnemyShot.h"
#include "movement/MovementPattern.h"

// What an enemy is: its shape and movement (kind), what it does (trait) and
// the colour of the character that can hurt it.
struct EnemySpec
{
    EnemyKind kind = EnemyKind::Small;
    Trait trait = Trait::Plain;
    ShipType color = ShipType::Speeder;
    ShipType second = ShipType::Bomber;   // Armored: the core; Shifter: the colour it turns into

    static EnemySpec plain(EnemyKind k);
};

class Enemy : public Entity
{
public:
    Enemy(EnemyKind kind, QPointF center, std::unique_ptr<MovementPattern> movement);   // a plain one
    Enemy(const EnemySpec &spec, QPointF center, std::unique_ptr<MovementPattern> movement);

    void update(double dt, const Frame &frame) override;

    EnemyKind kind() const { return m_kind; }
    Trait trait() const { return m_trait; }
    // The character that can hurt it now (a shifter changes it, an armoured
    // one changes it when the shell breaks).
    ShipType color() const { return m_color; }
    bool canBeHurtBy(ShipType ship) const { return !m_shielded && !isDormant() && ship == m_color; }
    int hp() const { return m_hp; }
    struct Hit { bool killed = false; bool shellBroken = false; };
    Hit damage(int amount);            // kills at 0 hp; flashes otherwise
    const MovementPattern &movement() const { return *m_movement; }
    QPointF velocity() const { return m_velocity; }
    int score() const { return m_score; }
    // Unique for the whole program: unlike the address, never reused by a
    // later enemy (the Bot remembers its target by this).
    quint64 serial() const { return m_serial; }

    // Armoured: the shell (its colour) is still on; the core has `second`.
    bool hasShell() const { return m_shell > 0; }
    ShipType coreColor() const { return m_second; }
    // Shifter: blinking the colour it is about to take.
    bool shiftWarning() const { return m_shiftIn > 0 && m_shiftIn <= kShiftWarnTime(); }
    ShipType shiftColor() const { return m_second; }
    double shiftIn() const { return m_shiftIn; }   // s; <= 0 once shifted (or never)
    void setShiftIn(double s) { m_shiftIn = s; }
    void setOrbSpeed(double factor) { m_orbSpeed = factor; }
    // Splitter: what it bursts into.
    ShipType splitColor() const { return nextColor(m_color); }
    // Shooter: orbs it fired this frame, and the glow before.
    std::vector<OrbShot> takeShots() { return std::exchange(m_shots, {}); }
    bool startedWindupThisFrame() const { return m_windupStarted; }
    bool windingUp() const { return m_windup > 0; }
    // Escort: shielded while its generator (another enemy) is alive.
    void setGuard(quint64 serial, ShipType color) { m_guard = serial; m_guardColor = color; }
    quint64 guard() const { return m_guard; }
    ShipType guardColor() const { return m_guardColor; }
    void setShielded(bool on) { m_shielded = on; }
    bool shielded() const { return m_shielded; }
    // Linked pair: its partner (another enemy). Killed while the partner
    // lives, it only falls dormant: shots pass through it, and it wakes up
    // when the window closes, unless the partner dies first.
    void setPartner(quint64 serial, ShipType color) { m_partner = serial; m_partnerColor = color; }
    quint64 partner() const { return m_partner; }
    ShipType partnerColor() const { return m_partnerColor; }
    void fallDormant(double seconds);
    bool isDormant() const { return m_dormant > 0; }
    double dormant01() const;            // 1 just fallen, 0 waking up
    bool wokeThisFrame() const { return m_woke; }
    // Darkness: its colour can't be seen (grey) outside the player's light.
    void setHidden(bool on) { m_hidden = on; }
    bool hidden() const { return m_hidden; }

private:
    static double kShiftWarnTime();
    void refreshSprite();

    quint64 m_serial;
    EnemyKind m_kind;
    Trait m_trait;
    ShipType m_color;
    ShipType m_second;
    QString m_art;
    int m_hp;
    int m_shell = 0;
    int m_score;
    QPointF m_center;
    std::unique_ptr<MovementPattern> m_movement;
    double m_flash = 0;
    double m_age = 0;
    double m_shiftIn = 0;
    double m_fireTimer = 0;
    double m_orbSpeed = 1.0;
    double m_windup = 0;
    bool m_windupStarted = false;
    std::vector<OrbShot> m_shots;
    quint64 m_guard = 0;
    ShipType m_guardColor = ShipType::Speeder;
    bool m_shielded = false;
    bool m_hidden = false;
    quint64 m_partner = 0;
    ShipType m_partnerColor = ShipType::Speeder;
    double m_dormant = 0, m_dormantFor = 0;
    bool m_woke = false;
    QString m_spriteKey;
    QPointF m_velocity;
};

// An enemy of `spec` at `center`, with its standard movement.
std::unique_ptr<Enemy> makeEnemy(const EnemySpec &spec, QPointF center, double random01, double speed);
