#include "core/Level.h"
#include <QtGlobal>

namespace {

// The gentle ramp under every level: a bit faster and a bit denser each time.
constexpr double speedAt(int n) { return 1.0 + 0.005 * (n - 1); }
constexpr double paceAt(int n) { return 1.0 - 0.006 * (n - 1); }

constexpr const char *kNemesisTip = "Aimed orbs in pairs, then fans of three - be the colour that comes at you";
constexpr const char *kWardenTip = "Rings of orbs with a gap aimed at you - slip into the gap, or soak the arc";
constexpr const char *kHiveTip = "Spirals with one arm per colour, and a brood that splits";
constexpr const char *kPrismTip = "Walls in three colours - stand under your own colour, or switch to it";
constexpr const char *kChromaTip = "Everything you have learned, mirrored and faster";
constexpr const char *kGeminiTip = "Two mouths, two colours, one right after the other - switch between them";

#define WAVE(n, w, name, bg, mech, intro, kills, pace) \
    LevelInfo{n, w, name, bg, "", "", 0, mech, intro, kills, speedAt(n), paceAt(n) * pace, 1.0, ""}
#define BOSS(n, w, name, bg, boss, sprite, variant, mech, descent, tip) \
    LevelInfo{n, w, name, bg, boss, sprite, variant, mech, MechNone, 0, speedAt(n), paceAt(n), descent, tip}

const LevelInfo kLevels[kLevelCount] = {
    // World 1: The Range. The basics, then one idea at a time.
    WAVE(1, 1, "First Contact", "background", MechNone, MechNone, 28, 0.86),
    WAVE(2, 1, "Swarm", "background", MechSwarm, MechSwarm, 30, 0.85),
    WAVE(3, 1, "Shifting Colours", "background", MechShifter, MechShifter, 30, 0.85),
    WAVE(4, 1, "Return Fire", "background", MechShooter, MechShooter, 32, 0.86),
    BOSS(5, 1, "Nemesis", "background", "NEMESIS", "nemesis", 1, MechNone, 1.0, kNemesisTip),
    // World 2: Frozen Wastes. The wind, and armour.
    WAVE(6, 2, "Blizzard", "background2", MechWind, MechWind, 32, 1.00),
    WAVE(7, 2, "Ice Armour", "background2", MechArmor, MechArmor, 34, 0.80),
    WAVE(8, 2, "Whiteout", "background2", MechWind | MechShifter | MechSwarm, MechNone, 34, 0.95),
    WAVE(9, 2, "Glacier Guard", "background2", MechArmor | MechShooter, MechNone, 36, 0.88),
    BOSS(10, 2, "The Warden", "background2", "THE WARDEN", "warden", 2, MechWind, 1.3, kWardenTip),
    // World 3: Toxic Swamp. Things that split, things that protect.
    WAVE(11, 3, "Spawning Pools", "background3", MechSplitter, MechSplitter, 34, 0.80),
    WAVE(12, 3, "Hive Guard", "background3", MechEscort, MechEscort, 36, 0.66),
    WAVE(13, 3, "Brood", "background3", MechSplitter | MechSwarm | MechShooter, MechNone, 36, 1.00),
    WAVE(14, 3, "Infestation", "background3", MechEscort | MechShifter | MechSplitter, MechNone, 38, 0.76),
    BOSS(15, 3, "The Hive", "background3", "THE HIVE", "hive", 3, MechSwarm, 0.95, kHiveTip),
    // World 4: Volcano. Hot guns and falling rocks.
    WAVE(16, 4, "Overheat", "background4", MechHeat, MechHeat, 32, 0.98),
    WAVE(17, 4, "Ashfall", "background4", MechMeteor, MechMeteor, 38, 1.05),
    WAVE(18, 4, "Magma Shells", "background4", MechHeat | MechArmor | MechSwarm, MechNone, 38, 0.88),
    WAVE(19, 4, "Eruption", "background4", MechMeteor | MechShooter | MechSplitter, MechNone, 40, 1.02),
    BOSS(20, 4, "Prism", "background4", "PRISM", "prism", 4, MechHeat, 1.5, kPrismTip),
    // World 5: The Void. In the dark, everything at once.
    WAVE(21, 5, "Lights Out", "background5", MechDark, MechDark, 38, 0.72),
    WAVE(22, 5, "Phantoms", "background5", MechDark | MechShifter | MechShooter, MechNone, 40, 0.93),
    WAVE(23, 5, "Event Horizon", "background5", MechWind | MechMeteor | MechEscort, MechNone, 40, 0.74),
    WAVE(24, 5, "Last Stand", "background5", MechDark | MechArmor | MechSplitter | MechShooter | MechHeat, MechNone, 42, 0.95),
    BOSS(25, 5, "Chroma", "background5", "CHROMA", "chroma", 5, MechShifter, 0.75, kChromaTip),
    // World 6: Twin Moons. Everything comes in pairs.
    WAVE(26, 6, "Bound", "background6", MechLinked, MechLinked, 38, 0.80),
    WAVE(27, 6, "Crossed Wires", "background6", MechLinked | MechSwarm, MechNone, 40, 0.87),
    WAVE(28, 6, "Mirror Dance", "background6", MechLinked | MechShifter | MechShooter, MechNone, 40, 0.90),
    WAVE(29, 6, "Tangled", "background6", MechLinked | MechArmor | MechEscort | MechWind, MechNone, 42, 0.82),
    BOSS(30, 6, "Gemini", "background6", "GEMINI", "gemini", 6, MechLinked, 0.68, kGeminiTip),
};

#undef WAVE
#undef BOSS

} // namespace

const LevelInfo &levelInfo(int level)
{
    return kLevels[qBound(1, level, kLevelCount) - 1];
}

const char *worldName(int world)
{
    static const char *const kNames[kWorldCount] = {"The Range", "Frozen Wastes", "Toxic Swamp", "Volcano", "The Void",
                                                       "Twin Moons"};
    return kNames[qBound(1, world, kWorldCount) - 1];
}

int bossLevelOf(int level)
{
    return levelInfo(level).world * kLevelsPerWorld;
}

int starsFor(int health, int maxHealth)
{
    if (maxHealth <= 0 || health >= maxHealth)
        return 3;
    return health * 2 >= maxHealth ? 2 : 1;
}

MechanicInfo mechanicInfo(Mechanic m)
{
    switch (m) {
    case MechSwarm:    return {"Swarms", "SWARM",
                               "they come in formation, all one colour: switch once and sweep the line"};
    case MechShifter:  return {"Shifters", "SHIFTERS",
                               "these crystals change colour on the way down - they blink the next one first"};
    case MechShooter:  return {"Shooters", "SHOOTERS",
                               "they fire orbs of their own colour: be that colour and you absorb them"};
    case MechWind:     return {"Wind", "WIND",
                               "gusts push you sideways - the arrows show where the next one blows"};
    case MechArmor:    return {"Armour", "ARMOUR",
                               "break the shell with its colour, then the core needs another"};
    case MechSplitter: return {"Splitters", "SPLITTERS",
                               "they burst into two of the next colour: be ready to switch"};
    case MechEscort:   return {"Escorts", "ESCORTS",
                               "shielded while their generator lives: kill the pylon first"};
    case MechHeat:     return {"Overheat", "OVERHEAT",
                               "each gun heats up as it fires: rotate characters to keep shooting"};
    case MechMeteor:   return {"Meteors", "METEORS",
                               "rocks fall on the glowing marks: your colour is absorbed, the others hurt"};
    case MechDark:     return {"Darkness", "DARKNESS",
                               "colours show only inside your light: read them late, switch fast"};
    case MechLinked:   return {"Linked pairs", "LINKED PAIRS",
                               "kill one, then the other in time - or the first one wakes up"};
    case MechNone:     break;
    }
    return {"", "", ""};
}
