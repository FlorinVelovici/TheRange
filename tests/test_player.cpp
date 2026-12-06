#include <QtTest>
#include "core/Balance.h"
#include "core/Input.h"
#include "core/Frame.h"
#include "entities/Player.h"

class TestPlayer : public QObject
{
    Q_OBJECT
private slots:
    void movesAtShipSpeed()
    {
        Player p(Balance::playerArea());
        const double x0 = p.pos().x();
        Input in;
        in.keyDown(Qt::Key_D);
        p.update(0.1, Frame{in, {}});
        QCOMPARE(p.pos().x() - x0, Balance::ship(ShipType::Speeder).speed * 0.1);
    }

    void diagonalIsNotFaster()
    {
        Player p(Balance::playerArea());
        p.setPos({800, 800});
        const QPointF start = p.pos();
        Input in;
        in.keyDown(Qt::Key_D);
        in.keyDown(Qt::Key_W);
        p.update(0.05, Frame{in, {}});
        const QPointF d = p.pos() - start;
        const double dist = std::sqrt(d.x() * d.x() + d.y() * d.y());
        QVERIFY(qAbs(dist - Balance::ship(ShipType::Speeder).speed * 0.05) < 1e-6);
    }

    void staysInsideArea()
    {
        // In the original, A at the left edge fell through to D and moved you right.
        const QRectF area = Balance::playerArea();
        Player p(area);
        Input in;
        in.keyDown(Qt::Key_A);
        in.keyDown(Qt::Key_W);
        for (int i = 0; i < 200; ++i)
            p.update(0.05, Frame{in, {}});
        QCOMPARE(p.pos().x(), area.left());
        QCOMPARE(p.pos().y(), area.top());

        in.clear();
        in.keyDown(Qt::Key_D);
        in.keyDown(Qt::Key_S);
        for (int i = 0; i < 200; ++i)
            p.update(0.05, Frame{in, {}});
        QVERIFY(area.contains(p.bounds()));
        QCOMPARE(p.bounds().right(), area.right());
        QCOMPARE(p.bounds().bottom(), area.bottom());
    }

    void switchCyclesThroughShips()
    {
        Player p(Balance::playerArea());
        QCOMPARE(p.ship(), ShipType::Speeder);
        p.nextShip();
        QCOMPARE(p.ship(), ShipType::Bomber);
        p.nextShip();
        QCOMPARE(p.ship(), ShipType::Destroyer);
        p.nextShip();
        QCOMPARE(p.ship(), ShipType::Speeder);
    }

    void switchKeepsFeetAndStaysInside()
    {
        const QRectF area = Balance::playerArea();
        Player p(area);
        p.setPos({900, 800});
        const QPointF f = p.feet();
        p.nextShip();
        QCOMPARE(p.feet(), f);

        // Bigger ship in a corner must be pushed back inside.
        Input in;
        in.keyDown(Qt::Key_D);
        in.keyDown(Qt::Key_S);
        p.setShip(ShipType::Speeder);
        for (int i = 0; i < 200; ++i)
            p.update(0.05, Frame{in, {}});
        p.setShip(ShipType::Destroyer);
        QVERIFY(area.contains(p.bounds()));
    }

    void switchOncePerKeyPress()
    {
        Player p(Balance::playerArea());
        Input in;
        in.keyDown(Qt::Key_K);
        p.update(0.016, Frame{in, {}});
        in.endFrame();
        p.update(0.016, Frame{in, {}});   // K still held
        in.endFrame();
        QCOMPARE(p.ship(), ShipType::Bomber);
    }

    void pushingIntoWallIsNotWalking()
    {
        const QRectF area = Balance::playerArea();
        Player p(area);
        p.setPos({area.left(), 800});
        Input in;
        in.keyDown(Qt::Key_A);
        for (int i = 0; i < 30; ++i)
            p.update(0.016, Frame{in, {}});
        QCOMPARE(p.velocity(), QPointF(0, 0));
    }
};

QTEST_MAIN(TestPlayer)   // Player asks Art for sprite facts, which needs a GUI app
#include "test_player.moc"
