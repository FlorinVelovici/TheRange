#pragma once

// The two stages of a run. Beating the first boss opens the second: a new
// place, faster enemies and a boss that attacks differently.
struct LevelInfo
{
    const char *name;
    const char *background;   // art name
    const char *bossName;
    const char *bossSprite;   // art name
    int bossVariant;          // 1: Nemesis (aimed orbs), 2: the Warden (rings of orbs)
    double enemySpeed;        // multiplier on the mode's
    double spawnInterval;     // multiplier on the mode's
    double bossDescentTime;   // multiplier on the mode's (the Warden is harder to hit)
};

constexpr int kLevelCount = 2;

constexpr LevelInfo levelInfo(int level)
{
    return level <= 1 ? LevelInfo{"The Range", "background", "NEMESIS", "nemesis", 1, 1.0, 1.0, 1.0}
                      : LevelInfo{"Frozen Wastes", "background2", "THE WARDEN", "warden", 2, 1.1, 0.9, 1.15};
}
