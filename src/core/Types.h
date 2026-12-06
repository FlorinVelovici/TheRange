#pragma once

// The player's ships. Each one is built to kill one kind of enemy
// (Destroyer -> Big, Bomber -> Medium, Speeder -> Small); see stage 2.
enum class ShipType { Speeder, Bomber, Destroyer };
constexpr int kShipTypeCount = 3;

enum class EnemyKind { Small, Medium, Big, Boss };

inline const char *shipName(ShipType t)
{
    switch (t) {
    case ShipType::Speeder:   return "Speeder";
    case ShipType::Bomber:    return "Bomber";
    case ShipType::Destroyer: return "Destroyer";
    }
    return "?";
}
