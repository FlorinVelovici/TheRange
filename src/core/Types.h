#pragma once
#include <QColor>

// The player's characters. Each one is the only one that can destroy one
// kind of enemy: Speeder -> Small, Bomber -> Medium, Destroyer -> Big.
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

inline const char *enemyName(EnemyKind k)
{
    switch (k) {
    case EnemyKind::Small:  return "Small";
    case EnemyKind::Medium: return "Medium";
    case EnemyKind::Big:    return "Big";
    case EnemyKind::Boss:   return "Boss";
    }
    return "?";
}

// One colour per character; each enemy wears the colour of the character
// that can destroy it (the art uses the same colours).
inline QColor shipColor(ShipType t)
{
    switch (t) {
    case ShipType::Speeder:   return {54, 214, 255};
    case ShipType::Bomber:    return {224, 76, 255};
    case ShipType::Destroyer: return {255, 154, 46};
    }
    return Qt::white;
}
