#include <QtTest>
#include "core/Input.h"
#include "core/Gamepad.h"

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

    void remapSwapsAndRefusesFixedKeys()
    {
        Input in;
        QVERIFY(in.rebind(Action::Fire, Qt::Key_J));
        QCOMPARE(in.primaryKey(Action::Fire), int(Qt::Key_J));
        QVERIFY(in.rebind(Action::Nuke, Qt::Key_J));            // taken by Fire: swapped
        QCOMPARE(in.primaryKey(Action::Nuke), int(Qt::Key_J));
        QCOMPARE(in.primaryKey(Action::Fire), int(Qt::Key_Shift));
        QVERIFY(!in.rebind(Action::Fire, Qt::Key_W));           // movement stays
        QVERIFY(!in.rebind(Action::Fire, Qt::Key_1));           // so do 1 / 2 / 3
        QVERIFY(!in.rebind(Action::Fire, Qt::Key_P));           // and pause
        QVERIFY(!in.rebind(Action::Left, Qt::Key_J));           // and moving can't be remapped
        in.keyDown(Qt::Key_J);
        QVERIFY(in.pressed(Action::Nuke));
        in.resetBindings();
        QCOMPARE(in.primaryKey(Action::Fire), int(Qt::Key_Space));
        QCOMPARE(in.primaryKey(Action::Nuke), int(Qt::Key_Shift));
    }

    void deviceActionsArePressedOnceThenHeld()
    {
        Input in;
        in.setDeviceActions(Input::Pad, {Action::Fire});
        QVERIFY(in.pressed(Action::Fire));
        in.endFrame();
        in.setDeviceActions(Input::Pad, {Action::Fire});
        QVERIFY(!in.pressed(Action::Fire));
        QVERIFY(in.held(Action::Fire));
        in.setDeviceActions(Input::Pad, {});
        QVERIFY(!in.held(Action::Fire));
    }

    void gamepadMapping()
    {
        PadState p;
        QVERIFY(padActions(p).isEmpty());
        p.connected = true;
        p.x = -0.9;
        p.buttons[1] = true;   // B: the Bomber, and fire
        const QSet<Action> a = padActions(p);
        QVERIFY(a.contains(Action::Left) && a.contains(Action::Bomber) && a.contains(Action::Fire));
        p = {};
        p.connected = true;
        p.x = 0.2;             // dead zone
        p.buttons[7] = true;   // RT: nuke
        QCOMPARE(padActions(p), QSet<Action>({Action::Nuke}));
    }
};

QTEST_GUILESS_MAIN(TestInput)
#include "test_input.moc"
