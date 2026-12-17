#pragma once
#include <QPointF>
#include <QRandomGenerator>
#include <utility>
#include <vector>
#include "core/Difficulty.h"
#include "core/Types.h"
#include "entities/Entity.h"
#include "entities/EnemyShot.h"

// The boss: flies in, sweeps left/right in a smooth zig-zag (the 2019 one,
// without the jumps) while sinking slowly. Only the nuke hurts it. It has
// three phases by health, and every attack is announced by a wind-up that
// shows the colours coming. It never spawns anything itself: the Game takes
// its requests.
//
// One class, five bosses (variant):
//   1 Nemesis     aimed pairs (phase 2), fans of three (phase 3)
//   2 the Warden  rings with a gap aimed at you
//   3 the Hive    spirals with an arm per colour; summons swarms and splitters
//   4 Prism       walls in three colours; then sweeping beams
//   5 Chroma      mirrored spirals, rings, walls and beams, faster each phase
//   6 Gemini      crossfire: two mouths, two colours, one right after the
//                 other; summons linked pairs
class Boss : public Entity
{
public:
    using Shot = OrbShot;
    struct Summon
    {
        EnemyKind kind;
        QPointF at;
        double random01;
        Trait trait = Trait::Plain;
        ShipType color = ShipType::Speeder;
        ShipType second = ShipType::Speeder;
        int group = 0;   // linked pairs: the two of one pair share it
    };
    enum class Attack { None, Pair, Fan, Ring, Spiral, DoubleSpiral, Wall, Sweep, Twins, Crossfire };

    Boss(int hp, const DifficultySettings &mode, quint32 seed, double startX = 960,
         int variant = 1, const QString &sprite = "nemesis");

    void update(double dt, const Frame &frame) override;

    int variant() const { return m_variant; }
    int hp() const { return m_hp; }
    int maxHp() const { return m_maxHp; }
    int phase() const;                 // 1, 2, 3
    bool entering() const { return m_entering; }
    bool windingUp() const { return m_windup > 0; }
    bool recovering() const { return m_recover > 0; }
    bool streaming() const { return m_streamLeft > 0; }   // a spiral or a beam still coming out
    // Minions alive, told by the Game: a full screen means no new summons.
    void setMinionCount(int n) { m_minions = n; }
    bool startedWindupThisFrame() const { return m_windupStarted; }
    // The attack being wound up (or the next one) and its colours, shown at
    // its mouth so you can become the right character in time. For a wall
    // they are the sections, left to right.
    Attack nextAttack() const { return m_next; }
    std::vector<ShipType> upcomingColors() const;
    QPointF mouth() const;
    // Gemini's two mouths (left, right), for the crossfire.
    QPointF mouthOf(int side) const;
    double descent01() const;          // 0 at the start, 1 at the line
    bool reachedLine() const { return descent01() >= 1.0; }

    void hit();                        // one nuke
    void push(double fraction);        // sinks it by a part of the whole descent

    std::vector<Shot> takeShots() { return std::exchange(m_shots, {}); }
    std::vector<Summon> takeSummons() { return std::exchange(m_summons, {}); }

    // What a phase of a boss does (for the PHASE banner).
    static QString phaseText(int variant, int phase);
    // The attacks a boss cycles through in a phase (none: it only summons).
    static std::vector<Attack> attacksFor(int variant, int phase);

private:
    void summon();
    void startAttack(QPointF target);
    void stream(double dt);
    EnemyKind nextKind();
    double attackInterval() const;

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
    int m_attackIndex = 0;
    Attack m_next = Attack::None;
    // A stream: spirals and beams come out over time.
    Attack m_streaming = Attack::None;
    double m_streamLeft = 0;
    double m_streamTimer = 0;
    double m_streamAngle = 0;
    double m_streamTurn = 0;   // radians per step
    double m_flash = 0;
    bool m_white = false;
    int m_kindIndex = 0;
    int m_summonCount = 0;
    int m_groups = 0;
    QPointF m_aim;           // the crossfire's target, taken when it starts
    int m_crossSide = 0;     // the crossfire's mouths done so far
    EnemyKind m_order[3] = {EnemyKind::Small, EnemyKind::Medium, EnemyKind::Big};
    std::vector<Shot> m_shots;
    std::vector<Summon> m_summons;
};
