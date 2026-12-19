#pragma once

// 30 levels: 6 worlds of 5. Levels 1-4 of a world are waves that end after a
// number of kills, each one teaching a new mechanic or mixing the ones
// taught before; level 5 is the world's boss.

// What a level throws at you besides plain enemies (bit flags).
enum Mechanic : unsigned
{
    MechNone     = 0,
    MechSwarm    = 1u << 0,   // formations of one colour
    MechShifter  = 1u << 1,   // change colour on the way down (warned)
    MechShooter  = 1u << 2,   // fire orbs of their own colour
    MechWind     = 1u << 3,   // gusts push you sideways
    MechArmor    = 1u << 4,   // a shell of one colour around a core of another
    MechSplitter = 1u << 5,   // burst into two of the next colour
    MechEscort   = 1u << 6,   // shielded while their generator lives
    MechHeat     = 1u << 7,   // each character's gun overheats
    MechMeteor   = 1u << 8,   // coloured rocks fall on marked spots
    MechDark     = 1u << 9,   // colours show only near your light
    MechLinked   = 1u << 10,  // pairs on a tether: kill both, one right after the other
};
constexpr int kMechanicCount = 11;

struct MechanicInfo
{
    const char *name;    // short, for the level select
    const char *title;   // the tip shown when a level introduces it
    const char *tip;
};
MechanicInfo mechanicInfo(Mechanic m);
// The enemy mechanics (not the hazards): the Spawner picks among these.
constexpr unsigned kEnemyMechanics = MechSwarm | MechShifter | MechShooter | MechArmor | MechSplitter | MechEscort
                                     | MechLinked;

struct LevelInfo
{
    int number;               // 1..kLevelCount
    int world;                // 1..kWorldCount
    const char *name;
    const char *background;   // art name
    const char *bossName;     // "" on wave levels
    const char *bossSprite;   // art name
    int bossVariant;          // 0: no boss; 1 Nemesis, 2 Warden, 3 Hive, 4 Prism, 5 Chroma, 6 Gemini
    unsigned mechanics;       // Mechanic flags
    unsigned introduces;      // the one taught here (a tip at the start)
    int killTarget;           // wave levels: kills that clear it
    double enemySpeed;        // multiplier on the mode's
    double spawnInterval;     // multiplier on the mode's
    double bossDescentTime;   // multiplier on the mode's
    const char *bossTip;      // shown while the boss flies in

    bool isBoss() const { return bossVariant > 0; }
    int indexInWorld() const { return (number - 1) % 5 + 1; }
};

constexpr int kWorldCount = 6;
constexpr int kLevelsPerWorld = 5;
constexpr int kLevelCount = kWorldCount * kLevelsPerWorld;

const LevelInfo &levelInfo(int level);   // clamped to 1..kLevelCount
const char *worldName(int world);        // 1..kWorldCount
int bossLevelOf(int level);              // the boss level of the same world

// Stars for a cleared level, by the health left: 3 = no life lost,
// 2 = half or more left, 1 = cleared.
int starsFor(int health, int maxHealth);
