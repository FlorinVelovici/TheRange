#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include <algorithm>
#include "systems/BossFight.h"
#include "systems/Progress.h"

// Achievements and workshop perks: what earns them, and that they are kept.
class TestProgress : public QObject
{
    Q_OBJECT

    static bool has(const std::vector<Achievement> &list, Achievement a)
    {
        return std::find(list.begin(), list.end(), a) != list.end();
    }

private slots:
    void everyAchievementHasAKeyAndText()
    {
        QSet<QString> keys;
        for (int i = 0; i < kAchievementCount; ++i) {
            const AchievementInfo info = achievementInfo(Achievement(i));
            QVERIFY(*info.key && *info.name && *info.text);
            keys.insert(info.key);
        }
        QCOMPARE(keys.size(), kAchievementCount);   // no two share a key
    }

    void clearingALevelEarnsItsAchievements()
    {
        LevelOutcome o;
        o.level = 1;
        o.cleared = true;
        o.stars = 3;
        o.ricochets = 0;
        const auto got = earnedBy(o);
        QVERIFY(has(got, Achievement::FirstClear));
        QVERIFY(has(got, Achievement::Untouchable));
        QVERIFY(has(got, Achievement::Sharpshooter));
        QVERIFY(!has(got, Achievement::HardBoiled));
        QVERIFY(!has(got, Achievement::Nemesis));
    }

    void aLostLevelEarnsOnlyRunAchievements()
    {
        LevelOutcome o;
        o.level = 1;
        o.cleared = false;
        o.stars = 3;
        o.bestCombo = 30;
        const auto got = earnedBy(o);
        QVERIFY(!has(got, Achievement::FirstClear));
        QVERIFY(!has(got, Achievement::Untouchable));
        QVERIFY(has(got, Achievement::ComboArtist));   // the combo was still made
    }

    void eachBossHasItsOwn()
    {
        const Achievement bosses[] = {Achievement::Nemesis, Achievement::Warden, Achievement::Hive,
                                      Achievement::Prism, Achievement::Chroma};
        for (int v = 1; v <= 5; ++v) {
            LevelOutcome o;
            o.level = v * 5;
            o.cleared = true;
            o.boss = true;
            o.bossVariant = v;
            o.stars = 2;
            o.ricochets = 0;
            const auto got = earnedBy(o);
            for (int w = 1; w <= 5; ++w)
                QCOMPARE(has(got, bosses[w - 1]), w == v);
            QVERIFY(!has(got, Achievement::FlawlessBoss));   // 2 stars: a life was lost
            QVERIFY(!has(got, Achievement::Sharpshooter));   // wave levels only
        }
    }

    void theLogUnlocksOnceAndRemembers()
    {
        QTemporaryDir dir;
        QSettings settings(dir.filePath("t.ini"), QSettings::IniFormat);
        AchievementLog log(settings);
        LevelOutcome o;
        o.level = 1;
        o.cleared = true;
        o.stars = 1;
        o.ricochets = 3;
        QCOMPARE(log.count(), 0);
        const auto first = log.record(o);
        QCOMPARE(int(first.size()), 1);
        QCOMPARE(first.front(), Achievement::FirstClear);
        QVERIFY(log.record(o).empty());   // nothing new the second time
        QVERIFY(AchievementLog(settings).has(Achievement::FirstClear));
        QCOMPARE(AchievementLog(settings).count(), 1);
    }

    void perksOpenWithStarsAndCanBeTurnedOff()
    {
        QTemporaryDir dir;
        QSettings settings(dir.filePath("t.ini"), QSettings::IniFormat);
        Perks perks(settings);
        int last = 0;
        for (int i = 0; i < kPerkCount; ++i) {
            const Perk p = Perk(i);
            QVERIFY(perkInfo(p).stars > last);   // in order, each needs more stars
            last = perkInfo(p).stars;
            QVERIFY(last <= 75);
            QVERIFY(!perks.active(p, perkInfo(p).stars - 1));
            QVERIFY(perks.active(p, perkInfo(p).stars));   // on by default once open
        }
        perks.setOn(Perk::SpareHeart, false);
        QVERIFY(!Perks(settings).active(Perk::SpareHeart, 75));
    }

    void primedNukeStartsTheBarPartCharged()
    {
        DifficultySettings mode = settingsFor(Difficulty::Normal);
        mode.bossAfterKills = 0;
        BossFight plain(mode), primed(mode);
        primed.setHeadStart(PerkEffect::kNukeHead);
        for (BossFight *f : {&plain, &primed}) {
            f->update(0.01, 0);
            while (f->stage() != BossFight::Stage::Fight)
                f->update(0.5, 0);
        }
        QCOMPARE(plain.nukes(), 1);
        QCOMPARE(primed.nukes(), 1);
        QCOMPARE(plain.charge(), 0.0);
        QVERIFY(qAbs(primed.charge() - 0.5) < 1.0 / mode.killsPerNuke + 1e-9);
    }
};

QTEST_MAIN(TestProgress)
#include "test_progress.moc"
