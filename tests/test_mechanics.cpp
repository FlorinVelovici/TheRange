#include <QtTest>
#include "core/Balance.h"
#include "core/Frame.h"
#include "core/Input.h"
#include "core/Level.h"
#include "core/World.h"
#include "entities/Enemy.h"
#include "entities/EnemyShot.h"
#include "entities/Player.h"
#include "entities/Projectile.h"
#include "systems/Combat.h"
#include "systems/Hazards.h"
#include "systems/Spawner.h"

// The level mechanics: each one's rule, as pure logic.
class TestMechanics : public QObject
{
    Q_OBJECT

    static DifficultySettings normal() { return settingsFor(Difficulty::Normal); }

    struct Arena
    {
        World world;
        Player *player;
        Combat combat{1, settingsFor(Difficulty::Normal)};
        Score score;
        Arena() { player = world.add(std::make_unique<Player>(Balance::playerArea(), 5), 1); }
        Enemy *enemy(const EnemySpec &spec, QPointF at = {500, 300})
        {
            return world.add(std::make_unique<Enemy>(spec, at, nullptr), 1);
        }
        CombatEvents shoot(ShipType ship, QPointF at = {500, 300})
        {
            world.add(std::make_unique<Projectile>(ship, at), 1);
            const CombatEvents ev = combat.resolve(world, *player, score);
            world.sweep();
            return ev;
        }
    };

private slots:
    void plainEnemiesWearTheColourOfTheirKind()
    {
        Enemy e(EnemyKind::Medium, {500, 300}, nullptr);
        QCOMPARE(e.color(), ShipType::Bomber);
        QVERIFY(e.canBeHurtBy(ShipType::Bomber));
        QVERIFY(!e.canBeHurtBy(ShipType::Speeder));
    }

    void shifterWarnsThenChangesColour()
    {
        Input in;
        Enemy e({EnemyKind::Medium, Trait::Shifter, ShipType::Speeder, ShipType::Destroyer}, {500, 100}, nullptr);
        e.setShiftIn(2.0);
        QVERIFY(!e.shiftWarning());
        bool warned = false;
        for (int i = 0; i < 60 * 3; ++i) {
            e.update(1.0 / 60, Frame{in, {960, 900}});
            if (e.color() == ShipType::Speeder)
                warned |= e.shiftWarning();
        }
        QVERIFY(warned);                              // blinked the next colour first
        QCOMPARE(e.color(), ShipType::Destroyer);     // and took it
        QVERIFY(e.canBeHurtBy(ShipType::Destroyer));
        QVERIFY(!e.shiftWarning());
    }

    void armourNeedsTheShellColourThenTheCoreColour()
    {
        Arena a;
        Enemy *e = a.enemy({EnemyKind::Medium, Trait::Armored, ShipType::Destroyer, ShipType::Speeder});
        QVERIFY(e->hasShell());
        QCOMPARE(a.shoot(ShipType::Speeder).ricochets, 1);   // the core's colour can't touch the shell
        for (int i = 0; i < Balance::traitStats(Trait::Armored, EnemyKind::Medium).hp - 1; ++i)
            a.shoot(ShipType::Destroyer);
        QVERIFY(e->hasShell());
        const CombatEvents broke = a.shoot(ShipType::Destroyer);
        QCOMPARE(broke.shellsBroken, 1);
        QVERIFY(!e->hasShell());
        QCOMPARE(e->color(), ShipType::Speeder);        // the core shows
        QCOMPARE(a.shoot(ShipType::Destroyer).ricochets, 1);
        QCOMPARE(a.shoot(ShipType::Speeder).kills, 1);
        QCOMPARE(a.score.chain.color(), ShipType::Speeder);   // the kill counts for the core's colour
    }

    void splitterBurstsIntoTheNextColour()
    {
        Arena a;
        a.enemy({EnemyKind::Medium, Trait::Splitter, ShipType::Bomber, ShipType::Bomber});
        a.shoot(ShipType::Bomber);
        const CombatEvents ev = a.shoot(ShipType::Bomber);
        QCOMPARE(ev.kills, 1);
        QCOMPARE(int(ev.splits.size()), 1);
        QCOMPARE(ev.splits.front().color, nextColor(ShipType::Bomber));
    }

    void shooterFiresItsOwnColourWhichThatCharacterAbsorbs()
    {
        Input in;
        Enemy e({EnemyKind::Medium, Trait::Shooter, ShipType::Destroyer, ShipType::Destroyer}, {800, -60},
                makePattern(EnemyKind::Medium, 0.5, 1.0, Trait::Shooter));
        std::vector<OrbShot> shots;
        bool glowed = false;
        for (int i = 0; i < 60 * 8 && shots.empty(); ++i) {
            e.update(1.0 / 60, Frame{in, {960, 950}});
            glowed |= e.startedWindupThisFrame();
            shots = e.takeShots();
        }
        QVERIFY(glowed);                         // it glows before it fires
        QCOMPARE(int(shots.size()), 1);
        QCOMPARE(shots.front().color, ShipType::Destroyer);
        QVERIFY(shots.front().velocity.y() > 0);   // at the player, below

        Arena a;
        a.player->setShip(ShipType::Destroyer);
        a.world.add(std::make_unique<EnemyShot>(a.player->center(), QPointF(), ShipType::Destroyer), 1);
        const CombatEvents ev = a.combat.resolve(a.world, *a.player, a.score);
        QCOMPARE(ev.absorbed, 1);
        QCOMPARE(a.player->health(), 5);
    }

    void escortsAreShieldedWhileTheirGeneratorLives()
    {
        Arena a;
        Enemy *escort = a.enemy({EnemyKind::Small, Trait::Escort, ShipType::Speeder, ShipType::Bomber});
        escort->setGuard(12345, ShipType::Bomber);
        escort->setShielded(true);
        QVERIFY(!escort->canBeHurtBy(ShipType::Speeder));
        const CombatEvents ev = a.shoot(ShipType::Speeder);
        QCOMPARE(ev.kills, 0);
        QCOMPARE(int(ev.wrongShots.size()), 1);
        QVERIFY(ev.wrongShots.front().shielded);
        QCOMPARE(ev.wrongShots.front().needed, ShipType::Bomber);   // the generator's colour
        escort->setShielded(false);
        QCOMPARE(a.shoot(ShipType::Speeder).kills, 1);
    }

    void plainLevelsSpawnOnlyPlainEnemies()
    {
        Spawner s(5, normal());
        for (int i = 0; i < 60 * 120; ++i)
            for (const auto &sp : s.update(1.0 / 60))
                QCOMPARE(sp.trait, Trait::Plain);
    }

    void swarmsComeInFormationOfOneColour()
    {
        Spawner s(5, normal(), MechSwarm);
        int swarms = 0;
        for (int i = 0; i < 60 * 120; ++i) {
            const auto batch = s.update(1.0 / 60);
            std::vector<Spawner::Spawn> swarm;
            for (const auto &sp : batch)
                if (sp.trait == Trait::Swarmer)
                    swarm.push_back(sp);
            if (swarm.empty())
                continue;
            ++swarms;
            QCOMPARE(int(swarm.size()), Balance::kSwarmSize);
            for (const auto &sp : swarm) {
                QCOMPARE(sp.color, swarm.front().color);
                QVERIFY(sp.x >= 0 && sp.x <= Balance::kSceneWidth);
            }
        }
        QVERIFY(swarms > 3);
    }

    void escortGroupsAreAGeneratorAndTwoOtherColours()
    {
        Spawner s(9, normal(), MechEscort);
        int groups = 0;
        for (int i = 0; i < 60 * 120; ++i) {
            const auto batch = s.update(1.0 / 60);
            for (const auto &g : batch) {
                if (g.trait != Trait::Generator)
                    continue;
                ++groups;
                int escorts = 0;
                for (const auto &e : batch)
                    if (e.trait == Trait::Escort && e.group == g.group) {
                        ++escorts;
                        QVERIFY(e.color != g.color);
                        QCOMPARE(e.second, g.color);
                    }
                QCOMPARE(escorts, 2);
            }
        }
        QVERIFY(groups > 3);
    }

    void theVoidTurnsPlainEnemiesIntoPhantomsOfAnyColour()
    {
        Spawner s(3, normal(), MechDark);
        bool colours[3] = {};
        for (int i = 0; i < 60 * 60; ++i)
            for (const auto &sp : s.update(1.0 / 60)) {
                QCOMPARE(sp.trait, Trait::Phantom);
                colours[int(sp.color)] = true;
            }
        QVERIFY(colours[0] && colours[1] && colours[2]);
    }

    void windWarnsThenBlowsOneWay()
    {
        Wind w(7, 300);
        QCOMPARE(w.push(), 0.0);
        bool warned = false, blew = false;
        double peak = 0;
        for (int i = 0; i < 60 * 30; ++i) {
            const Wind::Phase before = w.phase();
            w.update(1.0 / 60);
            if (w.phase() == Wind::Phase::Gust && before == Wind::Phase::Calm)
                QFAIL("a gust without a warning");
            warned |= w.phase() == Wind::Phase::Warning;
            if (w.phase() == Wind::Phase::Gust) {
                blew = true;
                QVERIFY(w.push() * w.direction() >= 0);   // the way the arrows said
                peak = qMax(peak, qAbs(w.push()));
            } else {
                QCOMPARE(w.push(), 0.0);
            }
        }
        QVERIFY(warned && blew);
        QVERIFY(peak <= 300.0 + 1e-9);
        QVERIFY(peak > 250);
    }

    void gunsOverheatAndSwitchingKeepsYouShooting()
    {
        Heat h;
        int frames = 0;
        while (!h.overheated(ShipType::Speeder) && frames < 60 * 10) {
            h.update(1.0 / 60, ShipType::Speeder, true);
            ++frames;
        }
        QVERIFY(h.overheated(ShipType::Speeder));
        QVERIFY(frames > 60 * 2);                  // not after a couple of shots
        QVERIFY(!h.overheated(ShipType::Bomber));  // the others are fine
        // Firing with another character lets the hot one cool down.
        for (int i = 0; i < 60 && h.overheated(ShipType::Speeder); ++i)
            h.update(1.0 / 60, ShipType::Bomber, true);
        QVERIFY(h.level(ShipType::Speeder) < 1.0);
        for (int i = 0; i < 60 * 3; ++i)
            h.update(1.0 / 60, ShipType::Bomber, false);
        QVERIFY(!h.overheated(ShipType::Speeder));
        QVERIFY(h.level(ShipType::Speeder) <= Balance::kHeatRelease);
    }

    void meteorsFallOnScreenAndPairsDiffer()
    {
        MeteorRain rain(11);
        int strikes = 0, pairs = 0;
        for (int i = 0; i < 60 * 120; ++i) {
            const auto s = rain.update(1.0 / 60);
            strikes += int(s.size());
            for (const auto &m : s) {
                QVERIFY(m.x >= Balance::kSpawnMargin);
                QVERIFY(m.x <= Balance::kSceneWidth - Balance::kSpawnMargin);
            }
            if (s.size() == 2) {
                ++pairs;
                QVERIFY(s[0].color != s[1].color);
                QVERIFY(qAbs(s[0].x - s[1].x) >= 200);
            }
        }
        QVERIFY(strikes > 20);
        QVERIFY(pairs > 0);
    }

    void meteorsLiveUntilTheyPassTheBottom()
    {
        Input in;
        EnemyShot m({500, -60}, {0, Balance::kMeteorSpeed}, ShipType::Bomber, true);
        m.update(1.0 / 60, Frame{in, {}});
        QVERIFY(!m.isDead());   // above the screen at first, still falling
        for (int i = 0; i < 60 * 4; ++i)
            m.update(1.0 / 60, Frame{in, {}});
        QVERIFY(m.isDead());
    }

    void darknessShowsColoursNearTheLightOrTheGround()
    {
        const QPointF player(960, 950);
        QVERIFY(inLight({960, 950 - Balance::kLightRadius + 1}, player, Balance::kLightRadius));
        QVERIFY(!inLight({200, 200}, player, Balance::kLightRadius));
        QVERIFY(inLight({100, Balance::kRevealY + 1}, player, Balance::kLightRadius));
    }
};

QTEST_MAIN(TestMechanics)
#include "test_mechanics.moc"
