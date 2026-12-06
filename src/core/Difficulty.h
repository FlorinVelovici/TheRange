#pragma once
#include <QString>

enum class Difficulty { Easy, Normal, Hard };
constexpr int kDifficultyCount = 3;

// Everything a game mode changes, as multipliers on top of Balance.
struct DifficultySettings
{
    const char *name;
    double enemySpeed;        // multiplies every enemy movement speed
    double spawnInterval;     // multiplies the time between spawns (lower = more enemies)
    int playerHealth;
    double invulnTime;        // seconds of blinking after a hit
    bool escapeCostsHealth;   // does an enemy reaching the bottom hurt?
    int weightSmall, weightMedium, weightBig;
    double scoreMultiplier;
};

inline DifficultySettings settingsFor(Difficulty d)
{
    switch (d) {
    case Difficulty::Easy:   return {"Easy",   0.75, 1.40, 7, 1.8, false, 50, 35, 15, 0.5};
    case Difficulty::Normal: return {"Normal", 1.00, 1.00, 5, 1.2, true,  45, 35, 20, 1.0};
    case Difficulty::Hard:   return {"Hard",   1.30, 0.70, 3, 0.9, true,  35, 35, 30, 2.0};
    }
    return settingsFor(Difficulty::Normal);
}

inline QString difficultyKey(Difficulty d)
{
    return QString(settingsFor(d).name).toLower();
}

inline Difficulty difficultyFromKey(const QString &key, Difficulty fallback = Difficulty::Normal)
{
    for (int i = 0; i < kDifficultyCount; ++i)
        if (difficultyKey(Difficulty(i)) == key.toLower())
            return Difficulty(i);
    return fallback;
}
