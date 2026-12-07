#include "systems/PowerUps.h"

namespace PowerUps {

PowerKind pick(QRandomGenerator &rng, bool inFight, int health, int maxHealth)
{
    const int roll = rng.bounded(100);
    if (inFight)
        return roll < 30 ? PowerKind::Nuke : roll < 65 ? PowerKind::Shield : PowerKind::Rapid;
    if (health < maxHealth)
        return roll < 40 ? PowerKind::Heal : roll < 70 ? PowerKind::Shield : PowerKind::Rapid;
    return roll < 50 ? PowerKind::Shield : PowerKind::Rapid;
}

const char *name(PowerKind k)
{
    switch (k) {
    case PowerKind::Shield: return "SHIELD";
    case PowerKind::Rapid:  return "RAPID FIRE";
    case PowerKind::Heal:   return "+1 LIFE";
    case PowerKind::Nuke:   return "+1 NUKE";
    }
    return "";
}

const char *sprite(PowerKind k)
{
    switch (k) {
    case PowerKind::Shield: return "power_shield";
    case PowerKind::Rapid:  return "power_rapid";
    case PowerKind::Heal:   return "power_heal";
    case PowerKind::Nuke:   return "power_nuke";
    }
    return "";
}

QColor color(PowerKind k)
{
    switch (k) {
    case PowerKind::Shield: return {120, 220, 255};
    case PowerKind::Rapid:  return {255, 220, 80};
    case PowerKind::Heal:   return {255, 90, 120};
    case PowerKind::Nuke:   return {255, 140, 50};
    }
    return Qt::white;
}

} // namespace PowerUps
