#include <QtTest>
#include "core/Balance.h"
#include "core/Frame.h"
#include "core/Input.h"
#include "core/World.h"
#include "entities/Boss.h"
#include "systems/BossPatterns.h"
#include <cmath>
#include "entities/EnemyShot.h"
#include "entities/Nuke.h"
#include "entities/Player.h"
#include "entities/Projectile.h"
#include "systems/BossFight.h"
#include "systems/Combat.h"

class TestBoss : public QObject
{
    Q_OBJECT

    static DifficultySettings normal() { return settingsFor(Difficulty::Normal); }

    // Runs the boss until it has arrived at the top of the screen.
    static void arrive(Boss &b, const Input &in)
    {
        for (int i = 0; i < 600 && b.entering(); ++i)
            b.update(1.0 / 60, Frame{in, {960, 900}});
    }

private slots:
    void comesOnceAfterEnoughKills()
    {
        BossFight f(normal());
        QVERIFY(!f.update(0.1, normal().bossAfterKills - 1));
        QCOMPARE(f.stage(), BossFight::Stage::Waves);
        QVERIFY(!f.update(0.1, normal().bossAfterKills));
        QCOMPARE(f.stage(), BossFight::Stage::Warning);
        QVERIFY(!f.spawnsWaves());

        int spawned = 0;
        for (int i = 0; i < 600; ++i)   // 10 s, far past the warning
            spawned += f.update(1.0 / 60, 999);
        QCOMPARE(spawned, 1);   // the 2019 boss could appear again every 3 s
        QCOMPARE(f.stage(), BossFight::Stage::Fight);
    }

    void startsWithOneNukeAndChargesFromKills()
    {
        BossFight f(normal());
        f.addKills(50);   // kills before the fight don't count
        f.update(0, 999);
        while (!f.update(0.1, 999)) {}
        QCOMPARE(f.nukes(), 1);
        QCOMPARE(f.charge(), 0.0);

        QVERIFY(f.useNuke());
        QVERIFY(!f.useNuke());
        f.addKills(normal().killsPerNuke - 1);
        QCOMPARE(f.nukes(), 0);
        f.addKills(1);
        QCOMPARE(f.nukes(), 1);
    }

    void storesAtMostTwoNukes()
    {
        BossFight f(normal());
        f.update(0, 999);
        while (!f.update(0.1, 999)) {}
        f.addKills(normal().killsPerNuke * 10);
        QCOMPARE(f.nukes(), Balance::kMaxNukes);
        QCOMPARE(f.charge(), 1.0);   // the bar waits full
        QVERIFY(f.useNuke());
        QCOMPARE(f.nukes(), Balance::kMaxNukes);   // the full bar became a nuke
        QCOMPARE(f.charge(), 0.0);
    }

    void phasesFollowHealth()
    {
        Boss b(6, normal(), 1);
        QCOMPARE(b.phase(), 1);
        b.hit(); b.hit();
        QCOMPARE(b.phase(), 2);
        b.hit(); b.hit();
        QCOMPARE(b.phase(), 3);
        b.hit();
        QVERIFY(!b.isDead());
        b.hit();
        QVERIFY(b.isDead());
    }

    void phaseOneOnlySummonsOneColour()
    {
        Input in;
        Boss b(6, normal(), 7);
        arrive(b, in);
        int shots = 0;
        for (int i = 0; i < 60 * 20; ++i) {
            b.update(1.0 / 60, Frame{in, {960, 900}});
            const auto group = b.takeSummons();
            for (const auto &s : group)
                QCOMPARE(s.kind, group.front().kind);
            shots += int(b.takeShots().size());
        }
        QCOMPARE(shots, 0);   // no attacks in phase 1
    }

    void attacksAreAnnouncedAndPhaseThreeFiresAFan()
    {
        Input in;
        Boss b(6, normal(), 3);
        for (int i = 0; i < 4; ++i)
            b.hit();
        QCOMPARE(b.phase(), 3);
        arrive(b, in);

        bool sawWindup = false;
        for (int i = 0; i < 60 * 10; ++i) {
            b.update(1.0 / 60, Frame{in, {960, 900}});
            sawWindup |= b.startedWindupThisFrame();
            const auto shots = b.takeShots();
            if (!shots.empty()) {
                QVERIFY(sawWindup);   // never without the glow first
                QCOMPARE(int(shots.size()), 3);
                for (const auto &s : shots)
                    QVERIFY(s.velocity.y() > 0);   // all aimed down at the player
                return;
            }
        }
        QFAIL("the boss never attacked");
    }

    void sinksToTheLineInTheModesTime()
    {
        Input in;
        Boss b(6, normal(), 5);
        arrive(b, in);
        const int frames = int(normal().bossDescentTime * 60);
        for (int i = 0; i < frames - 120; ++i)
            b.update(1.0 / 60, Frame{in, {960, 900}});
        QVERIFY(!b.reachedLine());
        for (int i = 0; i < 180; ++i)
            b.update(1.0 / 60, Frame{in, {960, 900}});
        QVERIFY(b.reachedLine());
        QVERIFY(b.bounds().bottom() <= Balance::kPlayerAreaTop + 20);
    }

    void onlyTheNukeHurtsTheBoss()
    {
        World world;
        Input in;
        Player *player = world.add(std::make_unique<Player>(Balance::playerArea(), settingsFor(Difficulty::Normal).playerHealth));
        Boss *b = world.add(std::make_unique<Boss>(6, normal(), 1));
        arrive(*b, in);
        Combat combat(1, normal());
        Score score;

        auto *p = world.add(std::make_unique<Projectile>(ShipType::Destroyer, b->center()));
        combat.resolve(world, *player, score);
        QCOMPARE(b->hp(), 6);
        QVERIFY(p->isInert());   // bounced off

        world.add(std::make_unique<Nuke>(b->center()));
        const CombatEvents ev = combat.resolve(world, *player, score);
        QCOMPARE(b->hp(), 5);
        QCOMPARE(ev.nukeHits, 1);
    }

    void orbsHurtThePlayer()
    {
        World world;
        Player *player = world.add(std::make_unique<Player>(Balance::playerArea(), settingsFor(Difficulty::Normal).playerHealth));
        Combat combat(1, normal());
        Score score;
        player->setShip(ShipType::Speeder);
        auto *orb = world.add(std::make_unique<EnemyShot>(player->center(), QPointF(0, 400), ShipType::Bomber));
        const CombatEvents ev = combat.resolve(world, *player, score);
        QVERIFY(orb->isDead());
        QVERIFY(ev.playerHit);
        QCOMPARE(player->health(), normal().playerHealth - 1);
    }

    void orbsOfYourColourAreAbsorbed()
    {
        World world;
        Player *player = world.add(std::make_unique<Player>(Balance::playerArea(), settingsFor(Difficulty::Normal).playerHealth));
        player->setShip(ShipType::Bomber);
        Combat combat(1, normal());
        Score score;
        auto *orb = world.add(std::make_unique<EnemyShot>(player->center(), QPointF(0, 400), ShipType::Bomber));
        const CombatEvents ev = combat.resolve(world, *player, score);
        QVERIFY(orb->isDead());
        QVERIFY(!ev.playerHit);
        QCOMPARE(ev.absorbed, 1);
        QCOMPARE(player->health(), normal().playerHealth);
        QVERIFY(score.points > 0);
    }

    void absorbsChargeTheNuke()
    {
        DifficultySettings mode = normal();
        mode.bossAfterKills = 0;
        BossFight fight(mode);
        fight.update(0.01, 0);
        while (fight.stage() != BossFight::Stage::Fight)
            fight.update(0.1, 0);
        const int start = fight.nukes();   // the fight starts with one ready
        fight.addAbsorbs(Balance::kAbsorbsPerKill * mode.killsPerNuke - 1);
        QCOMPARE(fight.nukes(), start);
        fight.addAbsorbs(1);
        QCOMPARE(fight.nukes(), start + 1);
    }

    void phaseThreeFanHasOneOrbOfEachColour()
    {
        Boss b(6, normal(), 3);
        b.hit();
        b.hit();
        b.hit();
        b.hit();
        QCOMPARE(b.phase(), 3);
        Input in;
        std::vector<Boss::Shot> shots;
        for (int i = 0; i < 60 * 30 && shots.empty(); ++i) {
            b.update(1.0 / 60, Frame{in, QPointF(960, 950)});
            shots = b.takeShots();
        }
        QCOMPARE(shots.size(), size_t(3));
        QSet<int> colours;
        for (const auto &s : shots)
            colours.insert(int(s.color));
        QCOMPARE(colours.size(), 3);
    }

    // ---- Pattern geometry (systems/BossPatterns) ----

    void ringLeavesAGapAimedAtThePlayer()
    {
        namespace P = BossPatterns;
        const double aim = M_PI / 2;
        const auto shots = P::ring({960, 300}, aim, 300, 18, 25, 0);
        QVERIFY(shots.size() < 18 && shots.size() >= 15);
        QSet<int> colours;
        for (const auto &s : shots) {
            const double a = P::angleOf(s.velocity);
            QVERIFY(qAbs(std::remainder(a - aim, 2 * M_PI)) >= qDegreesToRadians(25.0));
            QVERIFY(qAbs(std::hypot(s.velocity.x(), s.velocity.y()) - 300) < 1e-6);
            colours.insert(int(s.color));
        }
        QCOMPARE(colours.size(), 3);
    }

    void spiralArmsKeepTheirColourAndSpreadEvenly()
    {
        namespace P = BossPatterns;
        const auto a = P::spiralStep({0, 0}, 0.3, 3, 250, 1);
        const auto b = P::spiralStep({0, 0}, 0.5, 3, 250, 1);
        QCOMPARE(int(a.size()), 3);
        for (int i = 0; i < 3; ++i) {
            QCOMPARE(a[i].color, b[i].color);                 // arm i, same colour every step
            QCOMPARE(a[i].color, P::colorAt(1 + i));
            const double gap = std::remainder(P::angleOf(a[(i + 1) % 3].velocity) - P::angleOf(a[i].velocity), 2 * M_PI);
            QVERIFY(qAbs(qAbs(gap) - 2 * M_PI / 3) < 1e-6);
        }
    }

    void wallHasThreeColouredSectionsWithGapsBetween()
    {
        namespace P = BossPatterns;
        const double gap = Balance::kWallGap;
        const auto shots = P::wall(200, 230, 2, Balance::kWallSpacing, gap);
        QVERIFY(!shots.empty());
        double last = -1;
        for (const auto &s : shots) {
            QCOMPARE(s.velocity.x(), 0.0);
            QVERIFY(s.velocity.y() > 0);
            QVERIFY(s.from.x() > last);
            last = s.from.x();
            const int section = P::wallSection(s.from.x(), gap);
            QVERIFY(section >= 0);
            QCOMPARE(s.color, P::colorAt(2 + section));       // left to right, as shown
        }
        // Standing where two colours meet, nothing falls on you.
        for (int k = 1; k <= 2; ++k)
            for (const auto &s : shots)
                QVERIFY(qAbs(s.from.x() - k * Balance::kSceneWidth / 3) >= gap / 2);
        QCOMPARE(P::wallSection(Balance::kSceneWidth / 3, gap), -1);
        QCOMPARE(P::wallSection(10, gap), 0);
        QCOMPARE(P::wallSection(Balance::kSceneWidth - 10, gap), 2);
    }

    void mirroredShotsAreSymmetricAroundTheAxis()
    {
        namespace P = BossPatterns;
        const auto a = P::spiralStep({800, 300}, 0.7, 2, 250, 0);
        const auto b = P::mirrored(a, 960);
        QCOMPARE(b.size(), a.size());
        for (size_t i = 0; i < a.size(); ++i) {
            QCOMPARE(b[i].from.x(), 1120.0);
            QCOMPARE(b[i].from.y(), a[i].from.y());
            QCOMPARE(b[i].velocity.x(), -a[i].velocity.x());
            QCOMPARE(b[i].velocity.y(), a[i].velocity.y());
            QCOMPARE(b[i].color, a[i].color);
        }
    }

    void fanAndPairAreAimedAndColoured()
    {
        namespace P = BossPatterns;
        const auto fan = P::fan({960, 300}, {0, 1}, 400, 0, 18);
        QCOMPARE(int(fan.size()), 3);
        QCOMPARE(P::angleOf(fan[1].velocity), M_PI / 2);    // the middle one straight at you
        QSet<int> c;
        for (const auto &s : fan)
            c.insert(int(s.color));
        QCOMPARE(c.size(), 3);
        const auto pair = P::aimedPair({960, 300}, {0, 1}, 400, 1);
        QCOMPARE(int(pair.size()), 2);
        QVERIFY(pair[0].color != pair[1].color);
    }

    // ---- The new bosses ----

    // Every boss's first attack shows exactly its colours before it comes,
    // and the shots (all of them, streams included) use only those colours.
    void newBossesTelegraphTheColoursTheyFire()
    {
        for (int variant : {3, 4, 5, 6}) {
            for (int hits : {0, 2, 4}) {
                Boss b(6, normal(), 11 + variant, 960, variant, "nemesis");
                for (int i = 0; i < hits; ++i)
                    b.hit();
                Input in;
                arrive(b, in);
                QSet<int> shown, fired;
                bool sawWindup = false;
                for (int i = 0; i < 60 * 12; ++i) {
                    b.update(1.0 / 60, Frame{in, {960, 950}});
                    if (b.startedWindupThisFrame()) {
                        if (sawWindup && !fired.isEmpty())
                            break;   // one whole attack is enough
                        sawWindup = true;
                        for (ShipType c : b.upcomingColors())
                            shown.insert(int(c));
                    }
                    for (const auto &s : b.takeShots()) {
                        QVERIFY2(sawWindup, "fired without a wind-up");
                        fired.insert(int(s.color));
                    }
                    b.takeSummons();
                }
                QVERIFY2(!fired.isEmpty(), qPrintable(QString("variant %1 phase %2 never fired").arg(variant).arg(b.phase())));
                for (int c : fired)
                    QVERIFY2(shown.contains(c), qPrintable(QString("variant %1: a colour it did not show").arg(variant)));
            }
        }
    }

    void theHiveSummonsSwarmsAndSplitters()
    {
        Boss b(6, normal(), 4, 960, 3, "hive");
        b.hit();
        b.hit();   // phase 2
        Input in;
        arrive(b, in);
        bool swarm = false, splitter = false;
        for (int i = 0; i < 60 * 40; ++i) {
            b.update(1.0 / 60, Frame{in, {960, 950}});
            b.takeShots();
            for (const auto &s : b.takeSummons()) {
                swarm |= s.trait == Trait::Swarmer;
                splitter |= s.trait == Trait::Splitter;
            }
        }
        QVERIFY(swarm && splitter);
    }

    void everyBossHasThreePhasesThatChangeSomething()
    {
        for (int v = 1; v <= 6; ++v) {
            QVERIFY(Boss::attacksFor(v, 1) != Boss::attacksFor(v, 2) || Boss::attacksFor(v, 2) != Boss::attacksFor(v, 3));
            QVERIFY(!Boss::attacksFor(v, 3).empty());
            QVERIFY(!Boss::phaseText(v, 2).isEmpty());
            QVERIFY(!Boss::phaseText(v, 3).isEmpty());
        }
        // The new bosses fight from the start.
        for (int v = 3; v <= 6; ++v)
            QVERIFY(!Boss::attacksFor(v, 1).empty());
    }

    void geminiCrossfireIsOneColourPerMouthAimedAtYou()
    {
        const QPointF from(700, 300), you(960, 950);
        for (int count : {1, 2, 3}) {
            const auto s = BossPatterns::crossfire(from, you, 360, ShipType::Bomber, count, 17);
            QCOMPARE(int(s.size()), count);
            for (const auto &o : s) {
                QCOMPARE(o.color, ShipType::Bomber);
                QVERIFY(qAbs(std::hypot(o.velocity.x(), o.velocity.y()) - 360) < 1e-6);
            }
            // the first (or the middle one of a fan) goes straight at you
            const auto &aimed = count == 3 ? s[1] : s[0];
            const QPointF d = you - from;
            QVERIFY(qAbs(std::atan2(aimed.velocity.y(), aimed.velocity.x()) - std::atan2(d.y(), d.x())) < 1e-6);
        }
    }

    void geminiFiresTwoColoursFromTwoMouthsOneAfterTheOther()
    {
        Boss b(6, normal(), 3, 960, 6, "gemini");
        Input in;
        arrive(b, in);
        std::vector<ShipType> shown;
        std::vector<std::pair<double, OrbShot>> fired;
        double t = 0;
        for (int i = 0; i < 60 * 8 && fired.size() < 2; ++i) {
            b.update(1.0 / 60, Frame{in, {960, 950}});
            t += 1.0 / 60;
            if (b.startedWindupThisFrame())
                shown = b.upcomingColors();
            for (const auto &s : b.takeShots())
                fired.push_back({t, s});
            b.takeSummons();
        }
        QCOMPARE(int(fired.size()), 2);   // phase 1: one orb from each mouth
        QCOMPARE(int(shown.size()), 2);
        QCOMPARE(fired[0].second.color, shown[0]);
        QCOMPARE(fired[1].second.color, shown[1]);
        QVERIFY(shown[0] != shown[1]);
        QVERIFY(fired[0].second.from.x() < fired[1].second.from.x());   // left, then right
        QVERIFY(qAbs(fired[1].first - fired[0].first - Balance::kCrossfireDelay) < 0.05);
    }

    void geminiSummonsLinkedPairs()
    {
        Boss b(6, normal(), 5, 960, 6, "gemini");
        Input in;
        arrive(b, in);
        int pairs = 0;
        for (int i = 0; i < 60 * 20; ++i) {
            b.update(1.0 / 60, Frame{in, {960, 950}});
            b.takeShots();
            const auto s = b.takeSummons();
            for (size_t k = 0; k + 1 < s.size(); k += 2) {
                QCOMPARE(s[k].trait, Trait::Twin);
                QCOMPARE(s[k].group, s[k + 1].group);
                QVERIFY(s[k].group != 0);
                QVERIFY(s[k].color != s[k + 1].color);
                ++pairs;
            }
        }
        QVERIFY(pairs >= 2);
    }
};

QTEST_MAIN(TestBoss)
#include "test_boss.moc"
