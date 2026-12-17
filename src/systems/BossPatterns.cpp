#include "systems/BossPatterns.h"
#include <QtMath>
#include <cmath>
#include "core/Balance.h"

namespace BossPatterns {

ShipType colorAt(int i)
{
    return ShipType(((i % 3) + 3) % 3);
}

double angleOf(QPointF dir)
{
    return qAtan2(dir.y(), dir.x());
}

namespace {
QPointF unit(double a) { return {qCos(a), qSin(a)}; }
} // namespace

std::vector<Shot> aimedPair(QPointF from, QPointF dir, double speed, int volley)
{
    std::vector<Shot> out;
    const double base = angleOf(dir);
    for (int i = 0; i < 2; ++i) {
        const double a = base + qDegreesToRadians(Balance::kBossFanAngle * (i - 0.5) * 0.6);
        out.push_back({from, unit(a) * speed, colorAt(volley + i)});
    }
    return out;
}

std::vector<Shot> fan(QPointF from, QPointF dir, double speed, int volley, double spreadDeg)
{
    std::vector<Shot> out;
    const double base = angleOf(dir);
    for (int i = -1; i <= 1; ++i)
        out.push_back({from, unit(base + qDegreesToRadians(spreadDeg * i)) * speed, colorAt(volley + i + 1)});
    return out;
}

std::vector<Shot> crossfire(QPointF from, QPointF target, double speed, ShipType color, int count, double spreadDeg)
{
    const QPointF d = target - from;
    const double base = qFuzzyIsNull(d.x()) && qFuzzyIsNull(d.y()) ? M_PI / 2 : angleOf(d);
    static const double kTwo[] = {0, 1}, kThree[] = {-1, 0, 1};
    const double *steps = count >= 3 ? kThree : kTwo;
    const int n = qBound(1, count, 3);
    std::vector<Shot> out;
    for (int i = 0; i < n; ++i)
        out.push_back({from, unit(base + qDegreesToRadians(spreadDeg * steps[i])) * speed, color});
    return out;
}

std::vector<Shot> ring(QPointF from, double aim, double speed, int count, double gapDeg, int volley)
{
    std::vector<Shot> out;
    for (int i = 0; i < count; ++i) {
        const double a = aim + M_PI * 2 * (i + 0.5) / count;
        if (qAbs(std::remainder(a - aim, 2 * M_PI)) < qDegreesToRadians(gapDeg))
            continue;
        out.push_back({from, unit(a) * speed, colorAt(volley + i * 3 / count)});
    }
    return out;
}

std::vector<Shot> spiralStep(QPointF from, double angle, int arms, double speed, int volley)
{
    std::vector<Shot> out;
    for (int i = 0; i < arms; ++i)
        out.push_back({from, unit(angle + 2 * M_PI * i / arms) * speed, colorAt(volley + i)});
    return out;
}

int wallSection(double x, double gap)
{
    const double third = Balance::kSceneWidth / 3;
    for (int k = 1; k <= 2; ++k)
        if (qAbs(x - k * third) < gap / 2)
            return -1;
    return qBound(0, int(x / third), 2);
}

std::vector<Shot> wall(double y, double speed, int volley, double spacing, double gap)
{
    std::vector<Shot> out;
    for (double x = spacing / 2; x < Balance::kSceneWidth; x += spacing) {
        const int section = wallSection(x, gap);
        if (section < 0)
            continue;
        out.push_back({{x, y}, {0, speed}, colorAt(volley + section)});
    }
    return out;
}

Shot beamStep(QPointF from, double angle, double speed, ShipType color)
{
    return {from, unit(angle) * speed, color};
}

std::vector<Shot> mirrored(const std::vector<Shot> &shots, double axis)
{
    std::vector<Shot> out;
    for (const Shot &s : shots)
        out.push_back({{2 * axis - s.from.x(), s.from.y()}, {-s.velocity.x(), s.velocity.y()}, s.color});
    return out;
}

} // namespace BossPatterns
