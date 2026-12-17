#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include "core/Level.h"
#include "systems/Records.h"
#include "ui/LevelSelect.h"

// The 30 levels: the table, the saved progress and the level select grid.
class TestLevels : public QObject
{
    Q_OBJECT
private slots:
    void sixWorldsOfFiveWithABossAtTheEnd()
    {
        QCOMPARE(kLevelCount, 30);
        for (int i = 1; i <= kLevelCount; ++i) {
            const LevelInfo &l = levelInfo(i);
            QCOMPARE(l.number, i);
            QCOMPARE(l.world, (i - 1) / 5 + 1);
            QCOMPARE(l.isBoss(), i % 5 == 0);
            QCOMPARE(bossLevelOf(i), l.world * 5);
            if (l.isBoss()) {
                QCOMPARE(l.bossVariant, l.world);   // one boss per world, in order
                QVERIFY(*l.bossName);
                QVERIFY(*l.bossTip);
            } else {
                QVERIFY(l.killTarget > 0);
            }
        }
        QCOMPARE(levelInfo(0).number, 1);    // clamped
        QCOMPARE(levelInfo(99).number, 30);
    }

    void killTargetsGrowWithinAWorld()
    {
        for (int i = 2; i <= kLevelCount; ++i)
            if (!levelInfo(i).isBoss() && levelInfo(i).indexInWorld() > 1)
                QVERIFY(levelInfo(i).killTarget >= levelInfo(i - 1).killTarget);
    }

    void everyMechanicIsTaughtBeforeItIsMixed()
    {
        // A mechanic shows up in a level only once a level has introduced it,
        // and every one of them is introduced somewhere.
        unsigned taught = 0;
        for (int i = 1; i <= kLevelCount; ++i) {
            const LevelInfo &l = levelInfo(i);
            QVERIFY((l.introduces & (l.introduces - 1)) == 0);   // at most one new idea per level
            QVERIFY((l.introduces & l.mechanics) == l.introduces);
            QVERIFY2((taught & l.introduces) == 0, "taught twice");
            taught |= l.introduces;
            QVERIFY2((l.mechanics & ~taught) == 0, qPrintable(QString("level %1 uses an untaught mechanic").arg(i)));
        }
        QCOMPARE(taught, (1u << kMechanicCount) - 1);
        for (int m = 0; m < kMechanicCount; ++m)
            QVERIFY(*mechanicInfo(Mechanic(1u << m)).tip);
    }

    void eachWorldHasItsOwnBackground()
    {
        for (int w = 1; w < kWorldCount; ++w)
            QVERIFY(QString(levelInfo(w * 5).background) != QString(levelInfo(w * 5 + 5).background));
        QCOMPARE(QString(worldName(5)), QString("The Void"));
    }

    void starsByHealthLeft()
    {
        QCOMPARE(starsFor(6, 6), 3);
        QCOMPARE(starsFor(5, 6), 2);
        QCOMPARE(starsFor(3, 6), 2);
        QCOMPARE(starsFor(2, 6), 1);
        QCOMPARE(starsFor(1, 5), 1);
        QCOMPARE(starsFor(3, 5), 2);
    }

    void progressUnlocksAndKeepsTheBest()
    {
        QTemporaryDir dir;
        QSettings s(dir.filePath("t.ini"), QSettings::IniFormat);
        LevelProgress p(s);
        QCOMPARE(p.unlocked(), 1);
        QVERIFY(p.isUnlocked(1));
        QVERIFY(!p.isUnlocked(2));
        QVERIFY(p.clear(1, 500, 2));
        QCOMPARE(p.unlocked(), 2);
        QVERIFY(!p.clear(1, 300, 1));   // nothing new opened
        QCOMPARE(p.best(1), 500);       // the best stays
        QCOMPARE(p.stars(1), 2);
        p.clear(1, 900, 3);
        QCOMPARE(p.best(1), 900);
        QCOMPARE(p.stars(1), 3);
        QCOMPARE(p.totalStars(), 3);
        // Replaying an old level never locks a later one.
        s.setValue("levels/unlocked", 10);
        QVERIFY(!p.clear(3, 100, 1));
        QCOMPARE(p.unlocked(), 10);
        // The last level opens nothing beyond itself.
        s.setValue("levels/unlocked", 30);
        QVERIFY(!p.clear(30, 100, 1));
        QCOMPARE(p.unlocked(), 30);
        QCOMPARE(s.value("levels/1/best").toInt(), 900);   // the documented keys
        // Who had cleared level 25 when it was the last finds 26 open.
        s.remove("levels");
        s.setValue("levels/unlocked", 25);
        s.setValue("levels/25/stars", 2);
        QCOMPARE(p.unlocked(), 26);
    }

    void gridMovesAndStopsAtTheEdges()
    {
        LevelGridModel g(7, 1);
        g.move(-1, 0);
        QCOMPARE(g.selected(), 1);
        g.move(0, -1);
        QCOMPARE(g.selected(), 1);
        g.move(1, 0);
        QCOMPARE(g.selected(), 2);
        g.move(0, 1);
        QCOMPARE(g.selected(), 7);   // a row is a world
        g.move(10, 10);
        QCOMPARE(g.selected(), 30);
        QVERIFY(!g.canPlay(30));
        QVERIFY(g.canPlay(7));
        QVERIFY(!g.canPlay(8));
        QCOMPARE(LevelGridModel::levelAt(LevelGridModel::column(13), LevelGridModel::row(13)), 13);
    }

    void gridCellsDoNotOverlap()
    {
        for (int a = 1; a <= kLevelCount; ++a)
            for (int b = a + 1; b <= kLevelCount; ++b)
                QVERIFY(!LevelSelectView::cellRect(a).intersects(LevelSelectView::cellRect(b)));
        QVERIFY(QRectF(0, 0, 1920, 1080).contains(LevelSelectView::cellRect(25)));
    }
};

QTEST_MAIN(TestLevels)
#include "test_levels.moc"
