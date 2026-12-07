#include <QtTest>
#include "core/Input.h"

class TestInput : public QObject
{
    Q_OBJECT
private slots:
    void heldWhileDown()
    {
        Input in;
        QVERIFY(!in.held(Action::Left));
        in.keyDown(Qt::Key_A);
        QVERIFY(in.held(Action::Left));
        in.keyUp(Qt::Key_A);
        QVERIFY(!in.held(Action::Left));
    }

    void severalKeysAtOnce()
    {
        // The original could only handle one key per event.
        Input in;
        in.keyDown(Qt::Key_A);
        in.keyDown(Qt::Key_W);
        in.keyDown(Qt::Key_Space);
        QVERIFY(in.held(Action::Left));
        QVERIFY(in.held(Action::Up));
        QVERIFY(in.held(Action::Fire));
        QVERIFY(!in.held(Action::Right));
    }

    void pressedOnlyFirstFrame()
    {
        Input in;
        in.keyDown(Qt::Key_E);
        QVERIFY(in.pressed(Action::SwitchShip));
        in.endFrame();
        QVERIFY(!in.pressed(Action::SwitchShip));
        QVERIFY(!in.held(Action::Left));
        in.keyDown(Qt::Key_E);   // still held: not a new press
        QVERIFY(!in.pressed(Action::SwitchShip));
    }

    void alternativeKeys()
    {
        Input in;
        in.keyDown(Qt::Key_Left);
        QVERIFY(in.held(Action::Left));
    }

    void clearReleasesEverything()
    {
        Input in;
        in.keyDown(Qt::Key_D);
        in.clear();
        QVERIFY(!in.held(Action::Right));
    }

    void keyNamesForInstructions()
    {
        Input in;
        QCOMPARE(in.keysFor(Action::SwitchShip), QString("E"));
        QCOMPARE(in.keysFor(Action::PrevShip), QString("Q"));
        QCOMPARE(in.keysFor(Action::Fire), QString("Space"));
        QCOMPARE(in.keysFor(Action::Nuke), QString("Shift"));
    }
};

QTEST_GUILESS_MAIN(TestInput)
#include "test_input.moc"
