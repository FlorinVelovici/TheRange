#include <QtTest>
#include "core/Difficulty.h"
#include "movement/MovementPattern.h"

class TestDifficulty : public QObject
{
    Q_OBJECT
private slots:
    void modesGetHarderInEveryWay()
    {
        const auto e = settingsFor(Difficulty::Easy);
        const auto n = settingsFor(Difficulty::Normal);
        const auto h = settingsFor(Difficulty::Hard);
        QVERIFY(e.enemySpeed < n.enemySpeed && n.enemySpeed < h.enemySpeed);
        QVERIFY(e.spawnInterval > n.spawnInterval && n.spawnInterval > h.spawnInterval);
        QVERIFY(e.playerHealth > n.playerHealth && n.playerHealth > h.playerHealth);
        QVERIFY(e.invulnTime > n.invulnTime && n.invulnTime > h.invulnTime);
        QVERIFY(e.weightBig < n.weightBig && n.weightBig < h.weightBig);
        QVERIFY(e.scoreMultiplier < n.scoreMultiplier && n.scoreMultiplier < h.scoreMultiplier);
    }

    void namesRoundTrip()
    {
        for (int i = 0; i < kDifficultyCount; ++i)
            QCOMPARE(difficultyFromKey(difficultyKey(Difficulty(i))), Difficulty(i));
        QCOMPARE(difficultyFromKey("HARD"), Difficulty::Hard);
        QCOMPARE(difficultyFromKey("nonsense"), Difficulty::Normal);
        QCOMPARE(difficultyFromKey(""), Difficulty::Normal);
    }

    void enemySpeedScalesMovement()
    {
        auto fall = [](double speed) {
            auto m = makePattern(EnemyKind::Big, 0.5, speed);
            QPointF c(500, 0);
            m->step(1.0, c, {});
            return c.y();
        };
        QVERIFY(qAbs(fall(1.3) - fall(1.0) * 1.3) < 1e-6);
    }
};

QTEST_GUILESS_MAIN(TestDifficulty)
#include "test_difficulty.moc"
