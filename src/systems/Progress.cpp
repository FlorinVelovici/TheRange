#include "systems/Progress.h"
#include <QSettings>
#include "core/Level.h"

namespace {
constexpr int kComboArtist = 24;     // best combo
constexpr int kChainReaction = 4;    // chains in a row
constexpr int kStarCollector = 30;
constexpr double kSurvivor = 60.0;   // seconds in endless
constexpr int kAllStars = kLevelCount * 3;

QString achievementKey(Achievement a) { return QString("achievements/") + achievementInfo(a).key; }
QString perkKey(Perk p) { return QString("perks/") + perkInfo(p).key; }
} // namespace

AchievementInfo achievementInfo(Achievement a)
{
    switch (a) {
    case Achievement::FirstClear:    return {"firstClear", "First steps", "clear level 1"};
    case Achievement::Untouchable:   return {"untouchable", "Untouchable", "clear a level without losing a life"};
    case Achievement::Sharpshooter:  return {"sharpshooter", "Sharpshooter", "clear a wave level with no ricochet"};
    case Achievement::ComboArtist:   return {"comboArtist", "Combo artist", "reach a combo of 24"};
    case Achievement::ChainReaction: return {"chainReaction", "Chain reaction", "4 colour chains in a row"};
    case Achievement::HardBoiled:    return {"hardBoiled", "Hard boiled", "clear a level on Hard"};
    case Achievement::Nemesis:       return {"nemesis", "Nemesis falls", "beat the boss of The Range"};
    case Achievement::Warden:        return {"warden", "Thaw", "beat the Warden"};
    case Achievement::Hive:          return {"hive", "Pest control", "beat the Hive"};
    case Achievement::Prism:         return {"prism", "Shattered", "beat Prism"};
    case Achievement::Chroma:        return {"chroma", "Every colour", "beat Chroma"};
    case Achievement::FlawlessBoss:  return {"flawlessBoss", "Flawless", "beat a boss without losing a life"};
    case Achievement::StarCollector: return {"starCollector", "Star collector", "30 stars"};
    case Achievement::WorldPerfect:  return {"worldPerfect", "Perfect world", "3 stars on every level of a world"};
    case Achievement::AllStars:      return {"allStars", "Constellation", "all 90 stars"};
    case Achievement::Survivor:      return {"survivor", "Survivor", "last a minute in endless"};
    case Achievement::DailyRun:      return {"dailyRun", "Daily player", "clear a level in the daily challenge"};
    case Achievement::Gemini:        return {"gemini", "Untangled", "beat Gemini, the last boss"};
    }
    return {"", "", ""};
}

std::vector<Achievement> earnedBy(const LevelOutcome &o)
{
    std::vector<Achievement> out;
    auto add = [&](bool when, Achievement a) {
        if (when)
            out.push_back(a);
    };
    add(o.bestCombo >= kComboArtist, Achievement::ComboArtist);
    add(o.bestChain >= kChainReaction, Achievement::ChainReaction);
    add(o.endlessTime >= kSurvivor, Achievement::Survivor);
    add(o.totalStars >= kStarCollector, Achievement::StarCollector);
    add(o.totalStars >= kAllStars, Achievement::AllStars);
    add(o.worldPerfect, Achievement::WorldPerfect);
    if (!o.cleared)
        return out;
    add(o.level == 1, Achievement::FirstClear);
    add(o.stars == 3, Achievement::Untouchable);
    add(!o.boss && o.ricochets == 0, Achievement::Sharpshooter);
    add(o.mode == Difficulty::Hard, Achievement::HardBoiled);
    add(o.daily, Achievement::DailyRun);
    if (o.boss) {
        const Achievement bosses[] = {Achievement::Nemesis, Achievement::Warden, Achievement::Hive,
                                      Achievement::Prism, Achievement::Chroma, Achievement::Gemini};
        add(o.bossVariant >= 1 && o.bossVariant <= 6, bosses[qBound(1, o.bossVariant, 6) - 1]);
        add(o.stars == 3, Achievement::FlawlessBoss);
    }
    return out;
}

bool AchievementLog::has(Achievement a) const
{
    return m_settings.value(achievementKey(a), false).toBool();
}

bool AchievementLog::unlock(Achievement a)
{
    if (has(a))
        return false;
    m_settings.setValue(achievementKey(a), true);
    return true;
}

int AchievementLog::count() const
{
    int n = 0;
    for (int i = 0; i < kAchievementCount; ++i)
        n += has(Achievement(i));
    return n;
}

std::vector<Achievement> AchievementLog::record(const LevelOutcome &o)
{
    std::vector<Achievement> fresh;
    for (Achievement a : earnedBy(o))
        if (unlock(a))
            fresh.push_back(a);
    if (!fresh.empty())
        m_settings.sync();
    return fresh;
}

PerkInfo perkInfo(Perk p)
{
    switch (p) {
    case Perk::SpareHeart:    return {"spareHeart", "Spare heart", "+1 health", 10};
    case Perk::PrimedNuke:    return {"primedNuke", "Primed nuke", "boss fights start with the 2nd nuke half charged", 20};
    case Perk::OpeningShield: return {"openingShield", "Opening shield", "a 6 s shield as each level starts", 35};
    case Perk::LongFuse:      return {"longFuse", "Long fuse", "the combo lasts 1 s longer", 50};
    }
    return {"", "", "", 0};
}

bool Perks::isOn(Perk p) const
{
    return m_settings.value(perkKey(p), true).toBool();   // on once open, unless turned off
}

void Perks::setOn(Perk p, bool on)
{
    m_settings.setValue(perkKey(p), on);
}
