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
    // Boss fight (stage 3).
    int bossAfterKills;       // kills before the boss comes
    int bossNukes;            // nuke hits that kill it
    int killsPerNuke;         // minion kills (right character) to charge a nuke
    double bossDescentTime;   // seconds until it reaches the line and you lose
};

inline DifficultySettings settingsFor(Difficulty d)
{
    switch (d) {
    case Difficulty::Easy:   return {"Easy",   0.70, 1.50, 8, 1.8, true,  50, 35, 15, 0.5, 10, 4, 2, 160};
    case Difficulty::Normal: return {"Normal", 0.90, 1.15, 7, 1.3, true,  45, 35, 20, 1.0, 15, 6, 3, 160};
    case Difficulty::Hard:   return {"Hard",   1.10, 1.00, 5, 1.0, true,  40, 35, 25, 2.0, 16, 6, 2, 125};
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
