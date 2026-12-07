#include <QtTest>
#include "core/Balance.h"
#include "core/Frame.h"
#include "core/Input.h"
#include "core/World.h"
#include "entities/Enemy.h"
#include "entities/Player.h"
#include "entities/Projectile.h"
#include "systems/Combat.h"

class TestCombat : public QObject
{
    Q_OBJECT

    struct Setup
    {
        World world;
        Player *player;
        Combat combat{1, settingsFor(Difficulty::Normal)};
        Score score;
        Setup() { player = world.add(std::make_unique<Player>(Balance::playerArea(), settingsFor(Difficulty::Normal).playerHealth)); }

        Enemy *enemy(EnemyKind k, QPointF c)
        {
            return world.add(std::make_unique<Enemy>(k, c, std::make_unique<StraightDown>(0)));
        }
        Projectile *shot(ShipType t, QPointF c)
        {
            return world.add(std::make_unique<Projectile>(t, c));
        }
    };

private slots:
    void rightCharacterDestroys()
    {
        Setup s;
        Enemy *e = s.enemy(EnemyKind::Small, {500, 300});
        Projectile *p = s.shot(ShipType::Speeder, {500, 300});
        s.combat.resolve(s.world, *s.player, s.score);
        QVERIFY(e->isDead());
        QVERIFY(p->isDead());
        QCOMPARE(s.score.points, Balance::enemy(EnemyKind::Small).score);
        QCOMPARE(s.score.kills, 1);
    }

    void wrongCharacterRicochets()
    {
        Setup s;
        Enemy *e = s.enemy(EnemyKind::Big, {500, 300});
        Projectile *p = s.shot(ShipType::Speeder, {500, 300});
        s.combat.resolve(s.world, *s.player, s.score);
        QVERIFY(!e->isDead());
        QCOMPARE(e->hp(), Balance::enemy(EnemyKind::Big).hp);
        QVERIFY(!p->isDead());
        QVERIFY(p->isInert());
        QCOMPARE(s.score.ricochets, 1);
        QCOMPARE(s.score.points, 0);

        // A bounced shot can't hurt anything afterwards.
        s.combat.resolve(s.world, *s.player, s.score);
        QCOMPARE(e->hp(), Balance::enemy(EnemyKind::Big).hp);
    }

    void bigTakesThreeHits()
    {
        Setup s;
        Enemy *e = s.enemy(EnemyKind::Big, {500, 300});
        for (int i = 0; i < 2; ++i) {
            s.shot(ShipType::Destroyer, {500, 300});
            s.combat.resolve(s.world, *s.player, s.score);
            s.world.sweep();
            QVERIFY(!e->isDead());
        }
        s.shot(ShipType::Destroyer, {500, 300});
        s.combat.resolve(s.world, *s.player, s.score);
        QVERIFY(e->isDead());
    }

    void oneShotHitsOneEnemy()
    {
        Setup s;
        Enemy *a = s.enemy(EnemyKind::Small, {500, 300});
        Enemy *b = s.enemy(EnemyKind::Small, {505, 300});
        s.shot(ShipType::Speeder, {500, 300});
        s.combat.resolve(s.world, *s.player, s.score);
        QCOMPARE(int(a->isDead()) + int(b->isDead()), 1);
    }

    void touchingThePlayerHurtsOnce()
    {
        Setup s;
        s.enemy(EnemyKind::Medium, s.player->center());
        s.enemy(EnemyKind::Medium, s.player->center());
        s.combat.resolve(s.world, *s.player, s.score);
        QCOMPARE(s.player->health(), settingsFor(Difficulty::Normal).playerHealth - 1);   // invulnerable after the first
        QVERIFY(s.player->isInvulnerable());
    }

    void escapedEnemyCostsHealth()
    {
        Setup s;
        Enemy *e = s.enemy(EnemyKind::Small, {100, Balance::kSceneHeight + 100});
        s.combat.resolve(s.world, *s.player, s.score);
        QVERIFY(e->isDead());
        QCOMPARE(s.player->health(), settingsFor(Difficulty::Normal).playerHealth - 1);
        QCOMPARE(s.score.escaped, 1);
    }

    void modeScalesScoreAndEscapes()
    {
        World world;
        Player *player = world.add(std::make_unique<Player>(Balance::playerArea(), 7, 1.8));
        Combat combat(1, settingsFor(Difficulty::Easy));
        Score score;
        world.add(std::make_unique<Enemy>(EnemyKind::Big, QPointF(500, 300), std::make_unique<StraightDown>(0)))
            ->damage(2);
        world.add(std::make_unique<Projectile>(ShipType::Destroyer, QPointF(500, 300)));
        world.add(std::make_unique<Enemy>(EnemyKind::Small, QPointF(100, Balance::kSceneHeight + 100),
                                          std::make_unique<StraightDown>(0)));
        combat.resolve(world, *player, score);
        QCOMPARE(score.points, qRound(Balance::enemy(EnemyKind::Big).score * 0.5));
        QCOMPARE(score.escaped, 1);
        QCOMPARE(player->health(), 6);   // a monster on the ground costs health on every mode
    }

    void escapeBreaksTheComboAndSaysWhere()
    {
        Setup s;
        s.score.combo.kill();
        s.score.combo.kill();
        s.enemy(EnemyKind::Small, {321, Balance::kSceneHeight + 100});
        const CombatEvents ev = s.combat.resolve(s.world, *s.player, s.score);
        QCOMPARE(s.score.combo.chain(), 0);
        QCOMPARE(int(ev.escapedAt.size()), 1);
        QCOMPARE(ev.escapedAt.front().x(), 321.0);
    }

    void switchingGoesBothWays()
    {
        Player p(Balance::playerArea());
        Input in;
        auto tap = [&](int key) {
            in.keyDown(key);
            p.update(1.0 / 60, Frame{in, {}});
            in.endFrame();
            in.keyUp(key);
        };
        QCOMPARE(p.ship(), ShipType::Speeder);
        tap(Qt::Key_Q);   // back wraps around
        QCOMPARE(p.ship(), ShipType::Destroyer);
        tap(Qt::Key_E);
        QCOMPARE(p.ship(), ShipType::Speeder);
        tap(Qt::Key_E);
        QCOMPARE(p.ship(), ShipType::Bomber);
        tap(Qt::Key_Q);
        QCOMPARE(p.ship(), ShipType::Speeder);
    }

    void holdingFireRespectsCooldown()
    {
        Player p(Balance::playerArea());
        Input in;
        in.keyDown(Qt::Key_Space);
        int shots = 0;
        for (int i = 0; i < 60; ++i) {   // 1 s
            p.update(1.0 / 60, Frame{in, {}});
            shots += p.firedThisFrame();
        }
        const int expected = int(1.0 / Balance::weapon(ShipType::Speeder).cooldown) + 1;
        QVERIFY(qAbs(shots - expected) <= 1);
    }
};

QTEST_MAIN(TestCombat)
#include "test_combat.moc"
