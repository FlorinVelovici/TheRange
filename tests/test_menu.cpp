#include <QTemporaryDir>
#include <QtTest>
#include <QSettings>
#include "core/Input.h"
#include "systems/Records.h"
#include "ui/MenuModel.h"

class TestMenu : public QObject
{
    Q_OBJECT
private slots:
    void selectionWrapsAround()
    {
        MenuModel m({{1, "Play"}, {2, "Records"}, {3, "Exit"}});
        QCOMPARE(m.selectedId(), 1);
        m.move(-1);
        QCOMPARE(m.selectedId(), 3);
        m.move(1);
        m.move(1);
        QCOMPARE(m.selectedId(), 2);
        m.selectId(3);
        QCOMPARE(m.selectedIndex(), 2);
        m.select(99);   // ignored
        QCOMPARE(m.selectedIndex(), 2);
    }

    void startsAtTheGivenOption()
    {
        MenuModel m({{1, "a"}, {2, "b"}}, 1);
        QCOMPARE(m.selectedId(), 2);
        MenuModel empty;
        QCOMPARE(empty.selectedId(), -1);
        empty.move(1);   // no crash
    }

    void recordsKeepTheBestPerMode()
    {
        QTemporaryDir dir;
        QSettings s(dir.filePath("t.ini"), QSettings::IniFormat);
        Records r(s);
        QVERIFY(!r.hasLast());
        QCOMPARE(r.best(Difficulty::Hard), 0);

        RunResult run;
        run.mode = Difficulty::Hard;
        run.points = 300;
        run.kills = 12;
        run.time = 65;
        QVERIFY(r.submit(run));
        run.points = 200;
        QVERIFY(!r.submit(run));            // lower: not a record
        QCOMPARE(r.best(Difficulty::Hard), 300);
        QCOMPARE(r.best(Difficulty::Easy), 0);   // modes are separate

        // ... but it is still the last game (the 2019 one always showed 0).
        QVERIFY(r.hasLast());
        QCOMPARE(r.last().points, 200);
        QCOMPARE(r.last().kills, 12);
        QCOMPARE(r.last().mode, Difficulty::Hard);
    }

    void timeFormat()
    {
        QCOMPARE(formatTime(0), QString("0:00"));
        QCOMPARE(formatTime(125.7), QString("2:05"));
    }

    void escapeBothPausesAndGoesBack()
    {
        Input in;
        in.keyDown(Qt::Key_Escape);
        QVERIFY(in.pressed(Action::Pause));
        QVERIFY(in.pressed(Action::Back));
        QVERIFY(in.keysFor(Action::Confirm).contains("Space"));
    }
};

QTEST_MAIN(TestMenu)
#include "test_menu.moc"
