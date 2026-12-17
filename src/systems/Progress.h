#pragma once
#include <QString>
#include <vector>
#include "core/Difficulty.h"

class QSettings;

// What you keep between runs besides scores and stars: achievements, and the
// workshop perks that stars unlock. Pure logic over QSettings, unit-tested.

enum class Achievement {
    FirstClear, Untouchable, Sharpshooter, ComboArtist, ChainReaction, HardBoiled,
    Nemesis, Warden, Hive, Prism, Chroma, FlawlessBoss,
    StarCollector, WorldPerfect, AllStars, Survivor, DailyRun,
    Gemini,   // added with world 6: after the others, so the order of the old ones stays
};
constexpr int kAchievementCount = int(Achievement::Gemini) + 1;

struct AchievementInfo
{
    const char *key;    // for QSettings
    const char *name;
    const char *text;
};
AchievementInfo achievementInfo(Achievement a);

// How a level (or an endless run, or a daily challenge) ended: all that the
// achievements look at.
struct LevelOutcome
{
    int level = 1;
    bool cleared = false;
    bool boss = false;
    int bossVariant = 0;         // 1..6 when a boss level
    Difficulty mode = Difficulty::Normal;
    int stars = 0;               // 0..3, for a cleared level
    int ricochets = 0;           // in this level
    int bestCombo = 0;           // in the run
    int bestChain = 0;
    double endlessTime = 0;      // seconds survived after a boss, 0 if none
    bool daily = false;          // a daily challenge level
    int totalStars = 0;          // over all levels, after this one
    bool worldPerfect = false;   // every level of this world has 3 stars now
};

// The achievements this outcome earns (already unlocked ones included).
std::vector<Achievement> earnedBy(const LevelOutcome &o);

class AchievementLog
{
public:
    explicit AchievementLog(QSettings &settings) : m_settings(settings) {}
    bool has(Achievement a) const;
    bool unlock(Achievement a);   // true the first time
    int count() const;
    // Unlocks what the outcome earns; returns the new ones.
    std::vector<Achievement> record(const LevelOutcome &o);

private:
    QSettings &m_settings;
};

// Workshop perks: each opens at a number of stars and can then be turned on
// or off. Not used in the daily challenge, so its scores stay comparable.
enum class Perk { SpareHeart, PrimedNuke, OpeningShield, LongFuse };
constexpr int kPerkCount = int(Perk::LongFuse) + 1;

struct PerkInfo
{
    const char *key;
    const char *name;
    const char *text;
    int stars;   // needed to open it
};
PerkInfo perkInfo(Perk p);

class Perks
{
public:
    explicit Perks(QSettings &settings) : m_settings(settings) {}
    bool isOpen(Perk p, int totalStars) const { return totalStars >= perkInfo(p).stars; }
    bool isOn(Perk p) const;
    void setOn(Perk p, bool on);
    // On and open: what a run actually uses.
    bool active(Perk p, int totalStars) const { return isOn(p) && isOpen(p, totalStars); }

private:
    QSettings &m_settings;
};

// What the perks do, in numbers (also used by the HUD text).
namespace PerkEffect {
constexpr int kExtraHealth = 1;
constexpr double kNukeHead = 0.5;       // of the first nuke, ready when the boss comes
constexpr double kShieldSeconds = 6.0;  // at the start of each level
constexpr double kComboBonus = 1.0;     // seconds longer combo window
} // namespace PerkEffect
