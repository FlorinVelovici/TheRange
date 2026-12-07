#pragma once
#include <QPointF>
#include <QtMath>

// How a sprite is drawn this frame, on top of its position. Applied around
// the sprite's feet (bottom centre) so it rocks and squashes like it stands.
struct Pose
{
    double offsetY = 0;    // negative = lifted (walk bob)
    double rotation = 0;   // degrees, positive = leaning right
    double scaleX = 1;
    double scaleY = 1;
};

// "Fake" walk animation for a single static image: bob while walking,
// face and lean into the direction of travel (turning around with a quick
// flip), breathe while standing still.
// Pure logic, no Qt graphics, so it is unit-tested.
class ProceduralAnim
{
public:
    struct Params
    {
        double stepsPerSecond = 4.0;   // at full speed
        double bobHeight = 9.0;        // px
        double maxLean = 3.5;          // degrees (small: facing shows direction)
        double turnTime = 0.15;        // seconds to turn around
        double breatheRate = 0.45;     // breaths per second
        double breatheAmount = 0.022;  // fraction of height
        double response = 12.0;        // how fast lean/blend follow input (1/s)
    };

    ProceduralAnim() = default;
    explicit ProceduralAnim(Params p) : m_p(p) {}

    // velocity in px/s, maxSpeed in px/s
    void update(double dt, QPointF velocity, double maxSpeed);

    Pose pose() const { return m_pose; }
    bool steppedThisFrame() const { return m_stepped; }   // a foot just landed
    int facing() const { return m_facing; }               // +1 right, -1 left
    // Which of 4 walk frames to show (two per step), or -1 when standing.
    int walkFrame() const { return m_walkBlend > 0.5 ? int(qFloor(m_walkPhase * 2)) % 4 : -1; }

private:
    Params m_p;
    Pose m_pose;
    double m_walkPhase = 0;    // one unit = one step
    double m_breathPhase = 0;
    double m_walkBlend = 0;    // 0 = standing, 1 = walking
    double m_lean = 0;
    int m_facing = 1;
    double m_flip = 1;         // animates between +1 and -1 when turning
    bool m_stepped = false;
};
