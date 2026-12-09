#pragma once
#include <QPixmap>
#include "systems/Progress.h"
#include "systems/Upgrades.h"

// Icons for the inventory screens (achievements, workshop perks, upgrades)
// and the power-ups that fall in the game: pixel art drawn in code, like the
// sprites. Each kind has its own frame: a gold medal for an achievement, a
// cyan hexagon for a perk, a card for an upgrade, a gem for a power-up.
// 96x96, cached.
namespace Icons {

QPixmap achievement(Achievement a);
QPixmap perk(Perk p);
QPixmap upgrade(Upgrade u);
// 0 shield, 1 rapid fire, 2 heal, 3 nuke (PowerKind's order).
QPixmap powerUp(int kind);
// Not earned or not open yet: grey and dim. Cached by the pixmap.
QPixmap locked(const QPixmap &icon);

} // namespace Icons
