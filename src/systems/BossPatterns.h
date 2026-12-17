#pragma once
#include <QPointF>
#include <vector>
#include "core/Types.h"
#include "entities/EnemyShot.h"

// The bullet patterns of the bosses, as pure geometry: where each orb starts,
// where it goes and its colour. Colours always follow the volley: orb i of a
// pattern wears colourAt(volley + i), so the colours shown under the boss
// before an attack are exactly the ones that come.
namespace BossPatterns {

using Shot = OrbShot;

ShipType colorAt(int i);
double angleOf(QPointF dir);   // radians, 0 = right, pi/2 = down

// Nemesis, phase 2: two orbs side by side at you, in two colours.
std::vector<Shot> aimedPair(QPointF from, QPointF dir, double speed, int volley);
// Nemesis, phase 3: three orbs in a fan, one of each colour.
std::vector<Shot> fan(QPointF from, QPointF dir, double speed, int volley, double spreadDeg);
// The Warden: a ring of `count` orbs with a gap of gapDeg aimed at `aim`,
// in three arcs of one colour each.
std::vector<Shot> ring(QPointF from, double aim, double speed, int count, double gapDeg, int volley);
// The Hive: one step of a spiral, `arms` orbs evenly around `angle`;
// arm i is always colourAt(volley + i), so each arm keeps its colour.
std::vector<Shot> spiralStep(QPointF from, double angle, int arms, double speed, int volley);
// Prism: a wall of orbs across the screen at height y, falling, in three
// sections (left to right: colourAt(volley), +1, +2) with a narrow gap
// between sections.
std::vector<Shot> wall(double y, double speed, int volley, double spacing, double gap);
// The section of a wall at x (0, 1, 2), or -1 in a gap.
int wallSection(double x, double gap);
// Prism and Chroma: one orb of a sweeping beam.
Shot beamStep(QPointF from, double angle, double speed, ShipType color);
// Gemini: from one mouth at `target`, all in one colour: 1 orb, 2 (the
// second turned by spreadDeg) or 3 (a fan).
std::vector<Shot> crossfire(QPointF from, QPointF target, double speed, ShipType color, int count, double spreadDeg);
// Chroma: the same shots mirrored around the vertical line x = axis.
std::vector<Shot> mirrored(const std::vector<Shot> &shots, double axis);

} // namespace BossPatterns
