#pragma once
#include <QPointF>
#include <QRandomGenerator>
#include <utility>
#include <vector>
#include "core/Difficulty.h"
#include "core/Types.h"
#include "entities/Entity.h"

// The boss: flies in, sweeps left/right in a smooth zig-zag (the 2019 one,
// without the jumps) while sinking slowly. Only the nuke hurts it. It has
// three phases by health, and every attack is announced by a wind-up.
// It never spawns anything itself: the Game takes its requests.
class Boss : public Entity
{
public:
    struct Shot { QPointF from; QPointF velocity; ShipType color = ShipType::Speeder; };
    struct Summon { EnemyKind kind; QPointF at; double random01; };

    // variant 1: Nemesis; 2: the Warden (level 2), which fires rings of orbs.
    Boss(int hp, const DifficultySettings &mode, quint32 seed, double startX = 960,
         int variant = 1, const QString &sprite = "nemesis");

    void update(double dt, const Frame &frame) override;

    int hp() const { return m_hp; }
    int maxHp() const { return m_maxHp; }
    int phase() const;                 // 1, 2, 3
    bool entering() const { return m_entering; }
    bool windingUp() const { return m_windup > 0; }
    bool recovering() const { return m_recover > 0; }
    // Minions alive, told by the Game: a full screen means no new summons.
    void setMinionCount(int n) { m_minions = n; }
    bool startedWindupThisFrame() const { return m_windupStarted; }
    // The colours of the attack being wound up: shown at its mouth so you can
    // become the right character in time to absorb them.
    std::vector<ShipType> upcomingColors() const;
    QPointF mouth() const;
    double descent01() const;          // 0 at the start, 1 at the line
    bool reachedLine() const { return descent01() >= 1.0; }

    void hit();                        // one nuke
    void push(double fraction);        // sinks it by a part of the whole descent

    std::vector<Shot> takeShots() { return std::exchange(m_shots, {}); }
    std::vector<Summon> takeSummons() { return std::exchange(m_summons, {}); }

private:
    void summon();
    void fire(QPointF target);
    EnemyKind nextKind();

    DifficultySettings m_mode;
    int m_variant = 1;
    QString m_sprite;
    QRandomGenerator m_rng;
    int m_hp, m_maxHp;
    QPointF m_center;
    double m_baseY = 0;
    bool m_entering = true;
    double m_vx = 0;
    int m_dir = 1;
    double m_leg = 0;
    double m_t = 0;
    double m_summonTimer = 1.0;
    double m_attackTimer = 2.0;
    double m_windup = 0;
    double m_recover = 0;
    int m_minions = 0;
    bool m_windupStarted = false;
    int m_volley = 0;
    double m_flash = 0;
    bool m_white = false;
    int m_kindIndex = 0;
    EnemyKind m_order[3] = {EnemyKind::Small, EnemyKind::Medium, EnemyKind::Big};
    std::vector<Shot> m_shots;
    std::vector<Summon> m_summons;
};
