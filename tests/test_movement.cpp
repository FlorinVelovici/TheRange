#include <QtTest>
#include "core/Balance.h"
#include "movement/MovementPattern.h"

class TestMovement : public QObject
{
    Q_OBJECT
private slots:
    void straightGoesDownOnly()
    {
        StraightDown m(100);
        QPointF c(500, 0);
        for (int i = 0; i < 60; ++i)
            m.step(1.0 / 60, c, {});
        QCOMPARE(c.x(), 500.0);
        QVERIFY(qAbs(c.y() - 100) < 1e-6);
    }

    void zigzagAlternatesAndStaysInside()
    {
        ZigZag m(200, 400, 0.5, 100, 1820, 1);
        QPointF c(960, 0);
        int flips = 0, lastDir = m.direction();
        double minX = c.x(), maxX = c.x();
        for (int i = 0; i < 600; ++i) {
            m.step(1.0 / 60, c, {});
            if (m.direction() != lastDir) { ++flips; lastDir = m.direction(); }
            minX = qMin(minX, c.x());
            maxX = qMax(maxX, c.x());
        }
        QVERIFY(flips >= 15);                  // ~2 per second over 10 s
        QVERIFY(minX >= 100 && maxX <= 1820);
        QVERIFY(maxX - minX > 150);            // it really moves sideways
        QVERIFY(qAbs(c.y() - 2000) < 1e-6);    // and down at a steady rate
    }

    void zigzagBouncesOffEdge()
    {
        ZigZag m(200, 400, 10.0, 100, 1820, -1);
        QPointF c(120, 0);
        for (int i = 0; i < 30; ++i)
            m.step(1.0 / 60, c, {});
        QCOMPARE(m.direction(), 1);
        QVERIFY(c.x() >= 100);
    }

    void sineWavesThenDivesAtPlayer()
    {
        SineDive m(100, 150, 0.5, 600, 1.5, 100, 1820);
        QPointF c(960, 0);
        const QPointF player(400, 900);
        double minX = c.x(), maxX = c.x();
        for (int i = 0; i < 89; ++i) {          // just under 1.5 s
            m.step(1.0 / 60, c, player);
            minX = qMin(minX, c.x());
            maxX = qMax(maxX, c.x());
        }
        QVERIFY(!m.isDiving());
        QVERIFY(maxX - minX > 200);             // it waves

        for (int i = 0; i < 5; ++i)
            m.step(1.0 / 60, c, player);
        // First a warning: it stops and shakes, so the dive can be dodged.
        QVERIFY(m.isWarning());
        QVERIFY(!m.isDiving());
        const QPointF held = c;
        for (int i = 0; i < 10; ++i)
            m.step(1.0 / 60, c, player);
        QCOMPARE(c, held);
        for (int i = 0; i < 15; ++i)
            m.step(1.0 / 60, c, player);
        QVERIFY(m.isDiving());

        // Heads towards where the player was.
        const QPointF before = c;
        m.step(0.1, c, {1800, 0});              // player moving away doesn't steer it
        const QPointF d = c - before;
        QVERIFY(d.x() < 0 && d.y() > 0);
    }

    void neverDivesFromBesideThePlayer()
    {
        SineDive m(100, 50, 0.5, 600, 0.1, 100, 1820);
        QPointF c(960, 800);
        for (int i = 0; i < 60; ++i)
            m.step(1.0 / 60, c, {960, 850});
        QVERIFY(!m.isDiving());
    }

    void standardPatternsPerKind()
    {
        QVERIFY(dynamic_cast<ZigZag *>(makePattern(EnemyKind::Small, 0.3).get()));
        QVERIFY(dynamic_cast<SineDive *>(makePattern(EnemyKind::Medium, 0.3).get()));
        QVERIFY(dynamic_cast<StraightDown *>(makePattern(EnemyKind::Big, 0.3).get()));
    }
};

QTEST_GUILESS_MAIN(TestMovement)
#include "test_movement.moc"
