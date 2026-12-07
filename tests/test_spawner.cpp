#include <QtTest>
#include "core/Balance.h"
#include "systems/Spawner.h"

class TestSpawner : public QObject
{
    Q_OBJECT
private slots:
    void sameSeedSameRun()
    {
        Spawner a(42, settingsFor(Difficulty::Normal)), b(42, settingsFor(Difficulty::Normal));
        for (int i = 0; i < 600; ++i) {
            const auto sa = a.update(1.0 / 60), sb = b.update(1.0 / 60);
            QCOMPARE(sa.size(), sb.size());
            for (size_t j = 0; j < sa.size(); ++j) {
                QCOMPARE(sa[j].kind, sb[j].kind);
                QCOMPARE(sa[j].x, sb[j].x);
            }
        }
    }

    void firstSpawnAfterDelay()
    {
        Spawner s(1, settingsFor(Difficulty::Normal));
        QVERIFY(s.update(Balance::kFirstSpawn - 0.01).empty());
        QCOMPARE(s.update(0.02).size(), size_t(1));
    }

    void getsFasterOverTime()
    {
        Spawner s(7, settingsFor(Difficulty::Normal));
        const double early = s.interval();
        s.update(Balance::kSpawnRampTime);
        QVERIFY(s.interval() < early);
        QCOMPARE(s.interval(), Balance::kSpawnMin * settingsFor(Difficulty::Normal).spawnInterval);
    }

    void harderModesSpawnMore()
    {
        auto countIn = [](Difficulty d) {
            Spawner s(9, settingsFor(d));
            int n = 0;
            for (int i = 0; i < 60 * 60; ++i)
                n += int(s.update(1.0 / 60).size());
            return n;
        };
        const int easy = countIn(Difficulty::Easy), normal = countIn(Difficulty::Normal),
                  hard = countIn(Difficulty::Hard);
        QVERIFY(easy < normal);
        QVERIFY(normal < hard);
    }

    void allKindsAppearInsideTheScreen()
    {
        Spawner s(3, settingsFor(Difficulty::Normal));
        int counts[3] = {};
        for (int i = 0; i < 60 * 300; ++i)
            for (const auto &sp : s.update(1.0 / 60)) {
                QVERIFY(sp.kind != EnemyKind::Boss);
                ++counts[int(sp.kind)];
                QVERIFY(sp.x >= Balance::kSpawnMargin);
                QVERIFY(sp.x <= Balance::kSceneWidth - Balance::kSpawnMargin);
            }
        QVERIFY(counts[0] > counts[2]);   // small is the most common, big the rarest
        QVERIFY(counts[2] > 0);
    }
};

QTEST_GUILESS_MAIN(TestSpawner)
#include "test_spawner.moc"
