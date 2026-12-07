#include <QtTest>
#include "art/Art.h"
#include "core/Balance.h"
#include "core/Frame.h"
#include "core/Input.h"
#include "core/World.h"
#include "entities/Boss.h"
#include "entities/Enemy.h"
#include "entities/Player.h"
#include "entities/Projectile.h"
#include "fx/Synth.h"
#include "systems/Combat.h"
#include "systems/Combo.h"

class TestJuice : public QObject
{
    Q_OBJECT
private slots:
    void comboGrowsAndBreaks()
    {
        Combo c;
        QCOMPARE(c.multiplier(), 1);
        for (int i = 0; i < Combo::kPerStep; ++i)
            c.kill();
        QCOMPARE(c.multiplier(), 2);
        c.update(Combo::kWindow + 0.01);   // too slow: gone
        QCOMPARE(c.chain(), 0);
        QCOMPARE(c.best(), Combo::kPerStep);
        for (int i = 0; i < 100; ++i)
            c.kill();
        QCOMPARE(c.multiplier(), Combo::kMaxMultiplier);
        c.reset();
        QCOMPARE(c.multiplier(), 1);
    }

    void ricochetBreaksTheCombo()
    {
        World world;
        Player *player = world.add(std::make_unique<Player>(Balance::playerArea()));
        Combat combat(1, settingsFor(Difficulty::Normal));
        Score score;
        score.combo.kill();
        score.combo.kill();
        world.add(std::make_unique<Enemy>(EnemyKind::Big, QPointF(500, 300), std::make_unique<StraightDown>(0)));
        world.add(std::make_unique<Projectile>(ShipType::Speeder, QPointF(500, 300)));
        const CombatEvents ev = combat.resolve(world, *player, score);
        QCOMPARE(ev.ricochets, 1);
        QCOMPARE(score.combo.chain(), 0);
    }

    void comboMultipliesPoints()
    {
        World world;
        Player *player = world.add(std::make_unique<Player>(Balance::playerArea()));
        Combat combat(1, settingsFor(Difficulty::Normal));
        Score score;
        for (int i = 0; i < Combo::kPerStep - 1; ++i)
            score.combo.kill();   // the next kill reaches x2
        world.add(std::make_unique<Enemy>(EnemyKind::Small, QPointF(500, 300), std::make_unique<StraightDown>(0)));
        world.add(std::make_unique<Projectile>(ShipType::Speeder, QPointF(500, 300)));
        const CombatEvents ev = combat.resolve(world, *player, score);
        QCOMPARE(score.points, Balance::enemy(EnemyKind::Small).score * 2);
        QCOMPARE(int(ev.popups.size()), 1);
        QVERIFY(ev.popups.front().text.contains("x2"));
    }

    void aDodgedDiveCostsNoHealth()
    {
        World world;
        Input in;
        Player *player = world.add(std::make_unique<Player>(Balance::playerArea(), 5));
        Combat combat(1, settingsFor(Difficulty::Normal));
        Score score;
        // A medium that dives at a point far from the player and leaves the screen.
        auto *e = world.add(std::make_unique<Enemy>(EnemyKind::Medium, QPointF(200, 100),
                            std::make_unique<SineDive>(100, 0, 0.5, 900, 0.01, 100, 1820)));
        for (int i = 0; i < 400 && !e->isDead(); ++i) {
            world.update(1.0 / 60, Frame{in, {200, 1000}});
            combat.resolve(world, *player, score);
        }
        QVERIFY(e->isDead());
        QCOMPARE(player->health(), 5);
        QCOMPARE(score.escaped, 0);
    }

    void minionsThatGetThroughPushTheBoss()
    {
        Input in;
        Boss b(5, settingsFor(Difficulty::Normal), 1);
        for (int i = 0; i < 600 && b.entering(); ++i)
            b.update(1.0 / 60, Frame{in, {960, 900}});
        const double before = b.descent01();
        b.push(0.25);
        QVERIFY(qAbs(b.descent01() - before - 0.25) < 0.01);
    }

    void escapesInTheFightCostNoHealth()
    {
        World world;
        Player *player = world.add(std::make_unique<Player>(Balance::playerArea(), 5));
        Combat combat(1, settingsFor(Difficulty::Normal));
        combat.setEscapesHurt(false);
        Score score;
        world.add(std::make_unique<Enemy>(EnemyKind::Small, QPointF(200, Balance::kSceneHeight + 100),
                                          std::make_unique<StraightDown>(0)));
        const CombatEvents ev = combat.resolve(world, *player, score);
        QCOMPARE(ev.escaped, 1);
        QCOMPARE(player->health(), 5);
    }

    void everySoundIsMadeAndAudible()
    {
        for (int i = 0; i < kSfxCount; ++i) {
            const auto pcm = Synth::render(Sfx(i));
            QVERIFY2(pcm.size() > size_t(Synth::kRate / 50), Synth::name(Sfx(i)));
            QVERIFY2(pcm.size() < size_t(Synth::kRate * 3), Synth::name(Sfx(i)));
            int peak = 0;
            for (qint16 s : pcm)
                peak = qMax(peak, qAbs(int(s)));
            QVERIFY2(peak > 2000, Synth::name(Sfx(i)));      // not silent
            QVERIFY2(peak <= 30000, Synth::name(Sfx(i)));    // soft-clipped, no wrap-around
        }
    }

    void wavHeaderIsValid()
    {
        const auto pcm = Synth::render(Sfx::Hit);
        const QByteArray w = Synth::wav(pcm);
        QCOMPARE(w.left(4), QByteArray("RIFF"));
        QCOMPARE(w.mid(8, 4), QByteArray("WAVE"));
        QCOMPARE(w.size(), qsizetype(44 + pcm.size() * 2));
    }

    void outlineKeepsTheSize()
    {
        const QPixmap p = Art::outlined("small", shipColor(ShipType::Speeder), {84, 84});
        QCOMPARE(p.size(), QSize(84, 84));
        // The outline colour is really there.
        const QImage img = p.toImage();
        bool found = false;
        for (int y = 0; y < img.height() && !found; ++y)
            for (int x = 0; x < img.width() && !found; ++x)
                found = img.pixelColor(x, y).alpha() > 200 && img.pixelColor(x, y).rgb() == shipColor(ShipType::Speeder).rgb();
        QVERIFY(found);
    }
};

QTEST_MAIN(TestJuice)
#include "test_juice.moc"
