#pragma once
#include <QPointF>
#include <memory>
#include "core/Types.h"

// How an enemy moves. Each enemy owns one; new movements are new classes,
// nothing in Enemy has to change.
class MovementPattern
{
public:
    virtual ~MovementPattern() = default;

    // Moves `center` for this frame. playerCenter lets patterns aim.
    virtual void step(double dt, QPointF &center, QPointF playerCenter) = 0;

    // Visual tilt in degrees (e.g. leaning into a zig-zag).
    virtual double tilt() const { return 0; }

    // An enemy that leaves the screen while attacking (a dive you dodged)
    // has not "got through": it costs no health.
    virtual bool isAttacking() const { return false; }
};

// Straight down at a constant speed. Big enemies.
class StraightDown : public MovementPattern
{
public:
    explicit StraightDown(double speed) : m_speed(speed) {}
    void step(double dt, QPointF &center, QPointF playerCenter) override;

private:
    double m_speed;
};

// Down while sliding left/right, switching direction every leg and bouncing
// off the screen edges. Small enemies.
class ZigZag : public MovementPattern
{
public:
    ZigZag(double down, double side, double legTime, double minX, double maxX, int startDir);
    void step(double dt, QPointF &center, QPointF playerCenter) override;
    double tilt() const override { return m_dir * 14.0; }
    int direction() const { return m_dir; }

private:
    double m_down, m_side, m_legTime, m_minX, m_maxX;
    int m_dir;
    double m_t = 0;
};

// Floats down in a sine wave, then locks onto where the player is and dives.
// Medium enemies.
class SineDive : public MovementPattern
{
public:
    SineDive(double down, double amplitude, double hz, double diveSpeed, double diveAfter,
             double minX, double maxX);
    void step(double dt, QPointF &center, QPointF playerCenter) override;
    double tilt() const override { return m_tilt; }
    bool isDiving() const { return m_diving; }
    bool isWarning() const { return m_warn > 0; }
    bool isAttacking() const override { return m_diving; }

private:
    double m_down, m_amp, m_hz, m_diveSpeed, m_diveAfter, m_minX, m_maxX;
    bool m_started = false;
    bool m_diving = false;
    double m_x0 = 0, m_t = 0, m_tilt = 0;
    double m_warn = 0;   // counting down before the dive
    QPointF m_diveDir;
};

// Down at a steady speed, swaying left and right around where it started.
// Enemies made at the same moment with the same numbers sway together
// (swarm formations).
class Sway : public MovementPattern
{
public:
    Sway(double down, double amplitude, double hz, double minX, double maxX, double phase = 0);
    void step(double dt, QPointF &center, QPointF playerCenter) override;
    double tilt() const override { return m_tilt; }

private:
    double m_down, m_amp, m_hz, m_minX, m_maxX, m_phase;
    bool m_started = false;
    double m_x0 = 0, m_t = 0, m_tilt = 0;
};

// Comes in quickly to a height, then drifts down slowly while swaying:
// gives a shooter time on screen to fire.
class Hover : public MovementPattern
{
public:
    Hover(double enterSpeed, double hoverY, double drift, double amplitude, double hz, double minX, double maxX);
    void step(double dt, QPointF &center, QPointF playerCenter) override;
    double tilt() const override { return m_tilt; }
    bool hovering() const { return m_hovering; }

private:
    double m_enter, m_hoverY, m_drift, m_amp, m_hz, m_minX, m_maxX;
    bool m_hovering = false;
    double m_x0 = 0, m_t = 0, m_tilt = 0;
};

// The standard pattern for each kind, with the numbers from Balance.
// `random01` is a value in [0,1) used to vary timing/direction.
// `speed` multiplies every speed (the mode's enemySpeed). Enemies with a
// trait have their own movement (see Balance::traitStats).
std::unique_ptr<MovementPattern> makePattern(EnemyKind kind, double random01, double speed = 1.0,
                                             Trait trait = Trait::Plain);
