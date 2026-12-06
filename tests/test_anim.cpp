#include <QtTest>
#include "fx/ProceduralAnim.h"

class TestAnim : public QObject
{
    Q_OBJECT
private slots:
    void standingStillDoesNotBobOrLean()
    {
        ProceduralAnim a;
        for (int i = 0; i < 120; ++i)
            a.update(1.0 / 60, {0, 0}, 500);
        QCOMPARE(a.pose().offsetY, 0.0);
        QVERIFY(qAbs(a.pose().rotation) < 1e-9);
        QVERIFY(!a.steppedThisFrame());
    }

    void idleBreathesGently()
    {
        ProceduralAnim a;
        double lo = 1, hi = 1;
        for (int i = 0; i < 300; ++i) {
            a.update(1.0 / 60, {0, 0}, 500);
            lo = qMin(lo, a.pose().scaleY);
            hi = qMax(hi, a.pose().scaleY);
        }
        QVERIFY(hi > 1.01 && hi < 1.05);
        QVERIFY(lo < 0.99 && lo > 0.95);
    }

    void walkingBobsUpwardOnly()
    {
        ProceduralAnim::Params p;
        ProceduralAnim a(p);
        double minY = 0, maxY = -1;
        for (int i = 0; i < 120; ++i) {
            a.update(1.0 / 60, {500, 0}, 500);
            minY = qMin(minY, a.pose().offsetY);
            maxY = qMax(maxY, a.pose().offsetY);
        }
        QVERIFY(maxY <= 0.0);
        QVERIFY(minY < -p.bobHeight * 0.8);
        QVERIFY(minY >= -p.bobHeight - 1e-9);
    }

    void leansIntoDirection()
    {
        ProceduralAnim::Params p;
        ProceduralAnim right(p), left(p);
        for (int i = 0; i < 60; ++i) {
            right.update(1.0 / 60, {500, 0}, 500);
            left.update(1.0 / 60, {-500, 0}, 500);
        }
        QVERIFY(right.pose().rotation > p.maxLean * 0.9);
        QVERIFY(left.pose().rotation < -p.maxLean * 0.9);
        QVERIFY(right.pose().rotation <= p.maxLean + 1e-9);
    }

    void stepsAtExpectedRate()
    {
        ProceduralAnim::Params p;
        ProceduralAnim a(p);
        int steps = 0;
        for (int i = 0; i < 600; ++i) {   // 10 s at full speed
            a.update(1.0 / 60, {0, 500}, 500);
            steps += a.steppedThisFrame();
        }
        QVERIFY(qAbs(steps - int(p.stepsPerSecond * 10)) <= 1);
    }

    void frameRateIndependentLean()
    {
        ProceduralAnim a, b;
        for (int i = 0; i < 30; ++i)
            a.update(1.0 / 30, {500, 0}, 500);
        for (int i = 0; i < 144; ++i)
            b.update(1.0 / 144, {500, 0}, 500);
        QVERIFY(qAbs(a.pose().rotation - b.pose().rotation) < 1e-6);
    }

    void turnsToFaceDirection()
    {
        ProceduralAnim::Params p;
        ProceduralAnim a(p);
        a.update(1.0 / 60, {0, 0}, 500);
        QCOMPARE(a.facing(), 1);
        QVERIFY(a.pose().scaleX > 0);

        a.update(1.0 / 60, {-500, 0}, 500);
        QCOMPARE(a.facing(), -1);
        QVERIFY(a.pose().scaleX > 0);          // still mid-turn

        for (int i = 0; i < 60; ++i)
            a.update(1.0 / 60, {-500, 0}, 500);
        QVERIFY(a.pose().scaleX < -0.9);       // fully turned
        QVERIFY(a.pose().rotation < 0);        // leaning forward, i.e. left
    }

    void turnTakesTurnTime()
    {
        ProceduralAnim::Params p;
        ProceduralAnim a(p);
        int frames = 0;
        while (a.pose().scaleX > -0.99 && frames < 600) {
            a.update(1.0 / 120, {-500, 0}, 500);
            ++frames;
        }
        QVERIFY(qAbs(frames / 120.0 - p.turnTime) < 0.02);
    }

    void verticalMovementKeepsFacing()
    {
        ProceduralAnim a;
        for (int i = 0; i < 60; ++i)
            a.update(1.0 / 60, {-500, 0}, 500);
        for (int i = 0; i < 60; ++i)
            a.update(1.0 / 60, {0, 500}, 500);
        QCOMPARE(a.facing(), -1);
        for (int i = 0; i < 60; ++i)
            a.update(1.0 / 60, {0, 0}, 500);
        QCOMPARE(a.facing(), -1);
    }
};

QTEST_GUILESS_MAIN(TestAnim)
#include "test_anim.moc"
