#pragma once
#include "core/Types.h"

// The core design rule of TheRange, in one place.
constexpr bool canDamage(ShipType ship, EnemyKind enemy)
{
    switch (enemy) {
    case EnemyKind::Small:  return ship == ShipType::Speeder;
    case EnemyKind::Medium: return ship == ShipType::Bomber;
    case EnemyKind::Big:    return ship == ShipType::Destroyer;
    case EnemyKind::Boss:   return false;   // only the nuke (stage 3)
    }
    return false;
}

constexpr ShipType counterOf(EnemyKind enemy)
{
    switch (enemy) {
    case EnemyKind::Small:  return ShipType::Speeder;
    case EnemyKind::Medium: return ShipType::Bomber;
    default:                return ShipType::Destroyer;
    }
}
