#include <QtTest>
#include <cmath>
#include "art/Placeholders.h"
#include "core/Balance.h"
#include "core/Difficulty.h"
#include "core/World.h"
#include "entities/Enemy.h"
#include "entities/Player.h"
#include "entities/Projectile.h"
#include "fx/ProceduralAnim.h"
#include "fx/Synth.h"
#include "movement/MovementPattern.h"
#include "systems/BossFight.h"
#include "systems/Combat.h"
#include "systems/Spawner.h"
#include "systems/Tutorial.h"
#include "systems/Upgrades.h"
#include "entities/Projectile.h"
#include "systems/ColorChain.h"
#include "systems/Records.h"
#include <QDate>
#include <QSettings>
#include <QTemporaryDir>
#include "systems/TouchControls.h"
#include "systems/Share.h"
#include "ui/Inventory.h"
#include "systems/Leaderboard.h"
#include "systems/Challenge.h"
#include "art/Skins.h"
#include <QTemporaryDir>
#include "entities/Boss.h"
#include "core/Level.h"
#include "systems/PowerUps.h"
#include "core/Frame.h"
#include "core/Input.h"

// Tutorial, wrong-character help, endless, walk frames, music.
class TestExtras : public QObject
{
    Q_OBJECT
private slots:
    void tutorialTeachesOneKindAtATime()
    {
        Tutorial t(true);
        QVERIFY(t.active());
        for (EnemyKind k : {EnemyKind::Small, EnemyKind::Medium, EnemyKind::Big}) {
            QCOMPARE(t.kind(), k);
            QVERIFY(t.title().contains(enemyName(k), Qt::CaseInsensitive));
            for (int i = 0; i < Tutorial::kKillsPerStep; ++i) {
                t.update(0.016);
                t.kill();
            }
        }
        QVERIFY(!t.active());
        QVERIFY(t.showing());   // the "now mixed" outro
        t.update(Tutorial::kOutroTime + 0.1);
        QVERIFY(!t.showing());
    }

    void tutorialNeverGetsStuck()
    {
        Tutorial t(true);
        t.update(Tutorial::kStepTimeout + 0.1);
        QCOMPARE(t.kind(), EnemyKind::Medium);
        QVERIFY(!Tutorial(false).showing());
    }

    void tutorialFinishesOnce()
    {
        Tutorial t(true);
        int finished = 0;
        for (int i = 0; i < 3 * Tutorial::kKillsPerStep; ++i) {
            t.kill();
            t.update(0.01);
            finished += t.finishedThisFrame();
        }
        for (int i = 0; i < 400; ++i) {
            t.update(0.016);
            finished += t.finishedThisFrame();
        }
        QVERIFY(finished <= 1);
        QVERIFY(!t.showing());
    }

    void wrongShotSaysWhoWouldHaveWorked()
    {
        World world;
        Player *player = world.add(std::make_unique<Player>(Balance::playerArea()));
        Combat combat(1, settingsFor(Difficulty::Normal));
        Score score;
        world.add(std::make_unique<Enemy>(EnemyKind::Medium, QPointF(500, 300), std::make_unique<StraightDown>(0)));
        world.add(std::make_unique<Projectile>(ShipType::Speeder, QPointF(500, 300)));
        const CombatEvents ev = combat.resolve(world, *player, score);
        QCOMPARE(int(ev.wrongShots.size()), 1);
        QCOMPARE(ev.wrongShots.front().needed, ShipType::Bomber);
    }

    void endlessOnlyAfterVictory()
    {
        BossFight f(settingsFor(Difficulty::Normal));
        f.startEndless();
        QCOMPARE(f.stage(), BossFight::Stage::Waves);   // not before beating the boss
        f.win();
        QVERIFY(!f.spawnsWaves());
        f.startEndless();
        QCOMPARE(f.stage(), BossFight::Stage::Endless);
        QVERIFY(f.spawnsWaves());
        QVERIFY(!f.update(1.0, 1000));                  // never another boss
        f.lose();
        QCOMPARE(f.stage(), BossFight::Stage::Lost);
    }

    void paceSpeedsUpSpawning()
    {
        Spawner s(3, settingsFor(Difficulty::Normal));
        const double normal = s.interval();
        s.setPace(Balance::kEndlessMinPace);
        QCOMPARE(s.interval(), normal * Balance::kEndlessMinPace);
    }

    void walkFramesCycleWhileMoving()
    {
        ProceduralAnim a;
        QCOMPARE(a.walkFrame(), -1);
        QSet<int> seen;
        for (int i = 0; i < 120; ++i) {
            a.update(1.0 / 60, {500, 0}, 500);
            seen.insert(a.walkFrame());
        }
        QVERIFY(seen.contains(0) && seen.contains(1) && seen.contains(2) && seen.contains(3));
        for (int i = 0; i < 60; ++i)
            a.update(1.0 / 60, {}, 500);
        QCOMPARE(a.walkFrame(), -1);
    }

    void everyCharacterHasWalkFrames()
    {
        for (const char *c : {"speeder", "bomber", "destroyer"})
            for (int f = 0; f < 4; ++f)
                QVERIFY(!Placeholders::draw(QString("%1@%2").arg(c).arg(f)).isNull());
        QVERIFY(Placeholders::draw("speeder@9").isNull());
    }

    void powerUpsDropEveryTenComboKills()
    {
        QVERIFY(!PowerUps::dropsAt(0, 14));
        QVERIFY(PowerUps::dropsAt(14, 15));
        QVERIFY(PowerUps::dropsAt(13, 16));
        QVERIFY(!PowerUps::dropsAt(15, 16));
        QVERIFY(PowerUps::dropsAt(29, 30));
        QVERIFY(!PowerUps::dropsAt(15, 0));   // a broken combo drops nothing
    }

    void powerUpPicksFitTheSituation()
    {
        QRandomGenerator rng(7);
        for (int i = 0; i < 300; ++i) {
            QVERIFY(PowerUps::pick(rng, false, 5, 5) != PowerKind::Heal);   // nothing to heal
            QVERIFY(PowerUps::pick(rng, false, 3, 5) != PowerKind::Nuke);   // no boss
            QVERIFY(PowerUps::pick(rng, true, 3, 5) != PowerKind::Heal);
        }
    }

    void shieldTakesOneHitNotEscapes()
    {
        Player p(Balance::playerArea(), 5, 1.0);
        p.giveShield(PowerUps::kShieldTime);
        p.hurt();
        QCOMPARE(p.health(), 5);
        QVERIFY(p.takeShieldBreak());
        QVERIFY(!p.takeShieldBreak());
        p.update(1.0, Frame{Input(), {}});   // past the short safety window
        p.hurt();
        QCOMPARE(p.health(), 4);
        p.giveShield(PowerUps::kShieldTime);
        p.loseHealth();             // an escape is on you: the shield doesn't cover it
        QCOMPARE(p.health(), 3);
        p.heal();
        p.heal();
        p.heal();
        QCOMPARE(p.health(), 5);   // never above the maximum
    }

    void rapidFireShootsTwiceAsOften()
    {
        auto shotsIn = [](bool rapid) {
            Player p(Balance::playerArea());
            if (rapid)
                p.giveRapid(PowerUps::kRapidTime);
            Input in;
            in.keyDown(Qt::Key_Space);
            int shots = 0;
            for (int i = 0; i < 120; ++i) {
                p.update(1.0 / 60, Frame{in, {}});
                shots += p.firedThisFrame();
                in.endFrame();
            }
            return shots;
        };
        QVERIFY(shotsIn(true) >= shotsIn(false) * 1.6);   // about twice; frames round it down
    }

    void nukePowerUpOnlyInTheFight()
    {
        DifficultySettings mode = settingsFor(Difficulty::Normal);
        mode.bossAfterKills = 0;
        BossFight f(mode);
        f.grantNuke();
        QCOMPARE(f.nukes(), 0);   // waves: nothing to nuke
        f.update(0.01, 0);
        f.update(Balance::kBossWarningTime + 0.1, 0);
        QCOMPARE(f.stage(), BossFight::Stage::Fight);
        f.grantNuke();
        QCOMPARE(f.nukes(), 2);
        f.grantNuke();
        QCOMPARE(f.nukes(), Balance::kMaxNukes);
        QCOMPARE(f.charge(), 1.0);
    }

    void wardenFiresRingsWithAGapAtYou()
    {
        const DifficultySettings mode = settingsFor(Difficulty::Normal);
        Boss b(6, mode, 5, 960, 2, "warden");
        b.hit();
        b.hit();   // phase 2: it attacks
        QCOMPARE(b.phase(), 2);
        Input in;
        const QPointF player(960, 950);
        std::vector<Boss::Shot> shots;
        for (int i = 0; i < 60 * 30 && shots.empty(); ++i) {
            b.update(1.0 / 60, Frame{in, player});
            shots = b.takeShots();
        }
        QVERIFY(shots.size() >= size_t(Balance::kWardenRing - 2));
        for (const auto &s : shots) {   // nothing flies straight at the player
            const QPointF to = player - s.from;
            const double aim = qAtan2(to.y(), to.x()), a = qAtan2(s.velocity.y(), s.velocity.x());
            QVERIFY(qAbs(std::remainder(a - aim, 2 * M_PI)) >= qDegreesToRadians(Balance::kWardenGap) - 1e-6);
        }
    }

    void touchButtonsSwitchAndFire()
    {
        TouchControls t;
        QPointF bomber;
        for (const auto &b : t.buttons())
            if (b.action == Action::Bomber)
                bomber = b.center;
        t.begin(7, bomber + QPointF(10, -10));
        const QSet<Action> held = t.held();
        QVERIFY(held.contains(Action::Bomber));
        QVERIFY(held.contains(Action::Fire));
        QVERIFY(t.buttonDown(Action::Bomber));
        t.end(7);
        QVERIFY(t.held().isEmpty());
    }

    void touchNearestButtonSlideAndQuickTap()
    {
        TouchControls t;
        QPointF speeder, bomber, destroyer;
        for (const auto &b : t.buttons()) {
            if (b.action == Action::Speeder)   speeder = b.center;
            if (b.action == Action::Bomber)    bomber = b.center;
            if (b.action == Action::Destroyer) destroyer = b.center;
        }
        // Closer to the Bomber, but within the Speeder's (generous) reach too.
        const QPointF between = speeder + (bomber - speeder) * 0.6;
        t.begin(1, between);
        QVERIFY(t.buttonDown(Action::Bomber));
        QVERIFY(t.take().contains(Action::Bomber));   // the game reads every frame
        // Sliding onto the next button switches without lifting the thumb.
        t.move(1, destroyer);
        QVERIFY(t.held().contains(Action::Destroyer));
        QVERIFY(!t.held().contains(Action::Bomber));
        t.end(1);
        // A tap shorter than a frame: down and up before the game looks.
        QVERIFY(t.take().isEmpty());
        t.begin(2, speeder);
        t.end(2);
        QVERIFY(t.held().isEmpty());
        const QSet<Action> once = t.take();
        QVERIFY(once.contains(Action::Speeder));
        QVERIFY(once.contains(Action::Fire));
        QVERIFY(t.take().isEmpty());   // counted once
        // A finger the game already saw is not counted again when let go.
        t.begin(3, bomber);
        QVERIFY(t.take().contains(Action::Bomber));
        t.end(3);
        QVERIFY(t.take().isEmpty());
    }

    void touchButtonsMoveIntoTheSideBar()
    {
        TouchControls t;
        t.setSideRoom(100);   // too narrow: the usual row over the field
        QVERIFY(!t.inSide());
        for (const auto &b : t.buttons())
            QVERIFY(b.center.x() < Balance::kSceneWidth);
        t.setSideRoom(200);   // a phone wider than 16:9
        QVERIFY(t.inSide());
        for (const auto &b : t.buttons()) {
            QVERIFY(b.center.x() - b.radius > Balance::kSceneWidth);       // not over the game
            QVERIFY(b.center.x() + b.radius < Balance::kSceneWidth + 200);   // inside the bar
            QVERIFY(b.center.y() - b.radius > 0);
            QVERIFY(b.center.y() + b.radius < Balance::kSceneHeight);
        }
        for (size_t i = 0; i < t.buttons().size(); ++i)   // none overlap
            for (size_t j = i + 1; j < t.buttons().size(); ++j) {
                const auto &a = t.buttons()[i], &b = t.buttons()[j];
                const QPointF d = a.center - b.center;
                QVERIFY(qSqrt(d.x() * d.x() + d.y() * d.y()) > a.radius + b.radius);
            }
        t.begin(1, t.buttons()[1].center);   // still switch and fire
        QVERIFY(t.held().contains(Action::Bomber));
        t.begin(2, {-60, 700});              // the left bar moves you too
        QVERIFY(t.stickActive());
    }

    void leaderboardBoardsNamesAndTables()
    {
        using namespace Leaderboard;
        QCOMPARE(dailyBoard(QDate(2026, 12, 9)), QString("daily:2026-12-09"));
        QCOMPARE(levelBoard(7, Difficulty::Hard), QString("level:7:hard"));
        QCOMPARE(runBoard(Difficulty::Easy), QString("run:easy"));
        QCOMPARE(boardTitle("level:7:hard"), QString("Level 7 (Hard)"));
        QCOMPARE(boardTitle("run:normal"), QString("Best run (Normal)"));
        QCOMPARE(browseBoards(QDate(2026, 12, 9), Difficulty::Normal).size(), 2 + 3 + 3 + 25);
        QCOMPARE(browseBoards(QDate(2026, 12, 9), Difficulty::Normal)[1], QString("week:2026-12-07"));
        QCOMPARE(boardTitle("week:2026-12-07"), QString("Week of 2026-12-07"));
        QCOMPARE(boardTitle(endlessBoard(Difficulty::Hard)), QString("Endless (Hard)"));
        // Names: three capital letters, stepping wraps.
        QCOMPARE(stepLetter('A', -1), QChar('Z'));
        QCOMPARE(stepLetter('Z', 1), QChar('A'));
        QCOMPARE(stepLetter('C', 2), QChar('E'));
        QCOMPARE(cleanName("fl"), QString("FLA"));
        QCOMPARE(cleanName("f1l0o!x"), QString("FLO"));
        // The server's answers.
        const auto top = parseTop(R"({"board":"run:hard","top":[{"rank":1,"name":"ANA","score":5100,"seconds":120},)"
                                  R"({"rank":2,"name":"FLO","score":4200,"seconds":95}]})");
        QVERIFY(top && top->size() == 2);
        QCOMPARE(top->at(1).name, QString("FLO"));
        const QString t = table(*top, "FLO");
        QVERIFY(t.contains("ANA") && t.contains("5100") && t.contains("2:00"));
        QVERIFY(t.split('\n')[1].startsWith('>'));   // your own row
        QVERIFY(!parseTop("not json"));
        QCOMPARE(table({}, "FLO"), QString("No scores yet: be the first!"));
        const auto placed = parsePlaced(R"({"rank":3,"best":4200,"total":41})");
        QVERIFY(placed && placed->rank == 3 && placed->total == 41);
        QVERIFY(!allowedName("ASS") && !allowedName("PUL") && allowedName("FLO"));
        QCOMPARE(dailyLine({}, std::nullopt), QString("nobody yet today"));
        QCOMPARE(dailyLine(*top, std::nullopt), QString("top ANA 5100"));
        const auto you = parseYou(R"({"top":[],"total":9,"you":{"rank":4,"score":10}})");
        QVERIFY(you && you->rank == 4 && you->total == 9);
        QCOMPARE(dailyLine(*top, you), QString("top ANA 5100, you #4"));
        QCOMPARE(dailyLine(*top, Placed{1, 9}), QString("top ANA 5100: you!"));
        QVERIFY(!parseYou(R"({"top":[]})"));
        QCOMPARE(serverError(R"({"error":"too many scores, wait a minute"})"), QString("too many scores, wait a minute"));
    }

    void weeklyChallengeChangesOnMondays()
    {
        using namespace Challenge;
        QCOMPARE(weekStart(QDate(2026, 12, 9)), QDate(2026, 12, 7));    // Wednesday -> Monday
        QCOMPARE(weekStart(QDate(2026, 12, 13)), QDate(2026, 12, 7));   // Sunday
        QCOMPARE(weekStart(QDate(2026, 12, 14)), QDate(2026, 12, 14));  // Monday
        // Every twist comes round, one a week.
        QSet<int> seen;
        for (int w = 0; w < kTwistCount; ++w)
            seen.insert(int(twistFor(QDate(2026, 12, 7).addDays(7 * w))));
        QCOMPARE(seen.size(), kTwistCount);
        QVERIFY(weeklySeed(QDate(2026, 12, 7)) != weeklySeed(QDate(2026, 12, 14)));
        DifficultySettings mode = settingsFor(Difficulty::Normal);
        bool dark = false;
        applyTwist(Twist::Glass, mode, dark);
        QCOMPARE(mode.playerHealth, 2);
        QCOMPARE(mode.scoreMultiplier, 2.0);
        applyTwist(Twist::Dark, mode, dark);
        QVERIFY(dark);
    }

    void streakCountsDaysInARow()
    {
        using namespace Challenge;
        QTemporaryDir dir;
        QSettings settings(dir.filePath("s.ini"), QSettings::IniFormat);
        const QDate d(2026, 12, 1);
        QCOMPARE(played(settings, d).days, 1);
        QCOMPARE(played(settings, d).days, 1);              // twice a day counts once
        QCOMPARE(played(settings, d.addDays(1)).days, 2);
        QCOMPARE(streakDays(settings, d.addDays(2)), 2);     // not broken until a day is missed
        QCOMPARE(streakDays(settings, d.addDays(3)), 0);
        QCOMPARE(played(settings, d.addDays(5)).days, 1);   // missed days: start again
        Streak s;
        for (int i = 6; i <= 11; ++i)
            s = played(settings, d.addDays(i));
        QCOMPARE(s.days, 7);
        QVERIFY(s.newStar);
        QCOMPARE(bonusStars(settings), 1);
        QVERIFY(streakLine(3).contains("4 more"));
    }

    void friendsDareComesFromTheLink()
    {
        using namespace Challenge;
        const QDate today(2026, 12, 10);
        const auto r = parseRival("?beat=4321&by=FLO&day=2026-12-09", today);
        QVERIFY(r && r->name == "FLO" && r->score == 4321 && r->day == QDate(2026, 12, 9));
        QCOMPARE(rivalQuery(*r), QString("?beat=4321&day=2026-12-09&by=FLO"));
        QVERIFY(parseRival(rivalQuery(*r), today));                          // round trip
        QVERIFY(!parseRival("?beat=4321&day=2026-12-11", today));          // the future
        QVERIFY(!parseRival("?beat=4321&day=2026-10-01", today));          // too old
        QVERIFY(!parseRival("?beat=-5&day=2026-12-09", today));
        QVERIFY(!parseRival("?beat=lots&day=2026-12-09", today));
        QVERIFY(!parseRival("?test", today));
        QCOMPARE(parseRival("?beat=10&by=<b>x&day=2026-12-09", today)->name, QString());   // a bad name is dropped
        QCOMPARE(rivalResult(*r, 5000), QString("You beat FLO's 4321 by 679!"));
        QCOMPARE(rivalResult(*r, 100), QString("FLO still leads: 4321 to your 100"));
        QCOMPARE(rivalResult({{}, 50, today}, 10), QString("Your friend still leads: 50 to your 10"));
    }

    void skinsRecolourOnlyTheGreys()
    {
        QImage image(3, 1, QImage::Format_ARGB32);
        image.setPixel(0, 0, qRgb(128, 128, 128));   // metal
        image.setPixel(1, 0, qRgb(40, 200, 255));    // Speeder's cyan: says who it kills
        image.setPixel(2, 0, qRgb(20, 10, 28));      // the ink outline
        const QPixmap pixmap = QPixmap::fromImage(image);
        QCOMPARE(Skins::apply(pixmap, Skins::Skin::Classic).toImage().pixel(0, 0), image.pixel(0, 0));
        const QImage gold = Skins::apply(pixmap, Skins::Skin::Gold).toImage().convertToFormat(QImage::Format_ARGB32);
        QVERIFY(QColor(gold.pixel(0, 0)).hsvSaturationF() > 0.3);   // the grey took the colour
        QCOMPARE(gold.pixel(1, 0), image.pixel(1, 0));
        QCOMPARE(gold.pixel(2, 0), image.pixel(2, 0));
        for (int i = 1; i < Skins::kSkinCount; ++i)   // dearer as they go
            QVERIFY(Skins::info(Skins::Skin(i)).stars > Skins::info(Skins::Skin(i - 1)).stars);
    }

    void inventoryCursorStopsAtTheEdges()
    {
        // 17 achievements, 6 a row: rows of 6, 6 and 5.
        QCOMPARE(inventoryMove(0, 17, 6, -1, 0), 0);    // left edge
        QCOMPARE(inventoryMove(0, 17, 6, 1, 0), 1);
        QCOMPARE(inventoryMove(5, 17, 6, 1, 0), 5);     // right edge, no wrap
        QCOMPARE(inventoryMove(5, 17, 6, 0, 1), 11);
        QCOMPARE(inventoryMove(11, 17, 6, 0, 1), 16);   // the short last row: its last box
        QCOMPARE(inventoryMove(14, 17, 6, 0, 1), 14);   // bottom edge
        QCOMPARE(inventoryMove(14, 17, 6, 0, -1), 8);
        QCOMPARE(inventoryMove(1, 3, 3, 1, 0), 2);      // the upgrade choice: one row
        QCOMPARE(inventoryMove(2, 3, 3, 0, 1), 2);
    }

    void shareMessageSaysWhatTheRunDid()
    {
        ShareInfo s;
        s.points = 4200;
        s.level = 7;
        s.levelName = "Crossfire";
        QString m = shareMessage(s);
        QVERIFY(m.contains("4200") && m.contains("level 7 (Crossfire)") && m.contains("beat"));
        s.stars = 2;
        m = shareMessage(s);
        QVERIFY(m.startsWith("I cleared level 7"));
        QVERIFY(m.contains(QString(QChar(0x2605)) + QChar(0x2605) + QChar(0x2606)));
        s.endlessTime = 125;
        QVERIFY(shareMessage(s).contains("2:05"));
        s.daily = true;
        s.day = QDate(2026, 12, 9);
        m = shareMessage(s);
        QVERIFY(m.contains("daily challenge 2026-12-09") && m.contains("4200"));
        QVERIFY(!m.contains("level 7"));
    }

    void touchStickMovesInEightDirections()
    {
        TouchControls t;
        t.begin(1, {400, 800});
        t.move(1, {410, 805});   // inside the dead zone
        QVERIFY(t.held().isEmpty());
        t.move(1, {500, 800});
        QCOMPARE(t.held(), QSet<Action>({Action::Right}));
        t.move(1, {320, 720});
        QCOMPARE(t.held(), QSet<Action>({Action::Left, Action::Up}));
        QVERIFY(t.stickActive());
        const QPointF knob = t.stickKnob() - t.stickOrigin();
        QVERIFY(qSqrt(knob.x() * knob.x() + knob.y() * knob.y()) <= TouchControls::kStickRadius + 1e-6);
        // A second finger on a button works at the same time.
        t.begin(2, t.buttons()[0].center);
        QVERIFY(t.held().contains(Action::Fire));
        QVERIFY(t.held().contains(Action::Left));
        // The right half away from buttons does nothing.
        t.clear();
        t.begin(3, {1200, 300});
        QVERIFY(t.held().isEmpty());
        QVERIFY(!t.stickActive());
    }

    void dailySeedIsFixedPerDay()
    {
        const QDate d(2026, 12, 8);
        QCOMPARE(dailySeed(d), dailySeed(QDate(2026, 12, 8)));
        QVERIFY(dailySeed(d) != dailySeed(d.addDays(1)));
        QVERIFY(dailySeed(d) != 0);
    }

    void dailyBestIsPerDay()
    {
        QTemporaryDir dir;
        QSettings settings(dir.filePath("t.ini"), QSettings::IniFormat);
        Records r(settings);
        const QDate d(2026, 12, 8);
        QVERIFY(r.submitDaily(d, 500));
        QVERIFY(!r.submitDaily(d, 400));
        QCOMPARE(r.dailyBest(d), 500);
        QCOMPARE(r.dailyBest(d.addDays(1)), 0);
        QCOMPARE(r.best(Difficulty::Normal), 0);   // separate from the normal records
    }

    void colourChainsDoubleAndBreak()
    {
        ColorChain c;
        QCOMPARE(c.kill(ShipType::Bomber), 0);
        QCOMPARE(c.kill(ShipType::Bomber), 0);
        QCOMPARE(c.kill(ShipType::Bomber), ColorChain::kBase);          // chain 1
        QCOMPARE(c.kill(ShipType::Speeder), 0);                         // a new colour may start the next
        QCOMPARE(c.kill(ShipType::Speeder), 0);
        QCOMPARE(c.kill(ShipType::Speeder), ColorChain::kBase * 2);     // chain 2 doubles
        QCOMPARE(c.kill(ShipType::Destroyer), 0);
        QCOMPARE(c.kill(ShipType::Bomber), 0);                          // mixed: broken
        QCOMPARE(c.level(), 0);
        QCOMPARE(c.count(), 1);
        QCOMPARE(c.best(), 2);
    }

    void upgradesOfferDistinctAndStopAtMax()
    {
        Upgrades u;
        QRandomGenerator rng(3);
        auto offer = u.offer(rng);
        QCOMPARE(offer.size(), size_t(3));
        QVERIFY(offer[0] != offer[1] && offer[1] != offer[2] && offer[0] != offer[2]);
        u.take(Upgrade::Forgiving);
        u.take(Upgrade::Forgiving);   // max 1
        QCOMPARE(u.stacks(Upgrade::Forgiving), 1);
        for (int i = 0; i < 50; ++i)
            for (Upgrade o : u.offer(rng))
                QVERIFY(o != Upgrade::Forgiving);   // maxed out: never offered again
        // Take everything: nothing is left to offer.
        for (int i = 0; i < kUpgradeCount; ++i)
            for (int k = 0; k < 3; ++k)
                u.take(Upgrade(i));
        QVERIFY(u.offer(rng).empty());
        QVERIFY(Upgrades::killsFor(1) > Upgrades::killsFor(0));
    }

    void upgradeEffects()
    {
        Upgrades u;
        QCOMPARE(u.cooldownFactor(), 1.0);
        u.take(Upgrade::QuickHands);
        QVERIFY(u.cooldownFactor() < 1.0);
        u.take(Upgrade::Absorber);
        QCOMPARE(u.absorbFactor(), 2);
        u.take(Upgrade::SteadyCombo);
        Combo c;
        c.setBonus(u.comboWindowBonus());
        c.kill();
        c.update(Combo::kWindow + 0.5);   // past the normal window
        QCOMPARE(c.chain(), 1);           // still alive with the bonus
    }

    void piercingShotsGoThroughOneMore()
    {
        World world;
        Player *player = world.add(std::make_unique<Player>(Balance::playerArea(), 5), 1);
        Combat combat(1, settingsFor(Difficulty::Normal));
        Score score;
        auto *shot = world.add(std::make_unique<Projectile>(ShipType::Speeder, QPointF(500, 500)), 1);
        shot->setPierce(1);
        world.add(std::make_unique<Enemy>(EnemyKind::Small, QPointF(500, 500), nullptr), 1);
        combat.resolve(world, *player, score);
        QCOMPARE(score.kills, 1);
        QVERIFY(!shot->isDead());   // went through
        QCOMPARE(shot->pierce(), 0);
    }

    void laterLevelsAreHarder()
    {
        QCOMPARE(kLevelCount, 30);
        for (int i = 2; i <= kLevelCount; ++i)
            QVERIFY(levelInfo(i).enemySpeed > levelInfo(i - 1).enemySpeed);
        // Spawn rates are tuned per level (mechanics differ), but the ramp
        // under them makes the last world denser than the first.
        auto pace = [](int world) {
            double sum = 0;
            for (int l = world * 5 - 4; l <= world * 5; ++l)
                sum += levelInfo(l).spawnInterval;
            return sum / 5;
        };
        QVERIFY(pace(5) < pace(1));
        QVERIFY(pace(6) < pace(1));
        QVERIFY(levelInfo(25).spawnInterval < levelInfo(5).spawnInterval);
        QCOMPARE(levelInfo(10).bossVariant, 2);   // the Warden still guards the Frozen Wastes
        QCOMPARE(levelInfo(30).bossVariant, 6);   // and Gemini the Twin Moons, at the end
    }

    void musicLoopsAreWholeBarsAndAudible()
    {
        for (int i = 1; i < kMusicCount; ++i) {
            const Music m = Music(i);
            const auto pcm = Synth::music(m);
            QVERIFY(pcm.size() > size_t(Synth::kRate * 8));   // more than a few seconds
            int peak = 0;
            for (qint16 s : pcm)
                peak = qMax(peak, qAbs(int(s)));
            QVERIFY(peak > 8000);
            // The intensity layer plays along: exactly as long, and audible.
            const auto layer = Synth::musicLayer(m);
            QCOMPARE(layer.size(), pcm.size());
            int layerPeak = 0;
            for (qint16 s : layer)
                layerPeak = qMax(layerPeak, qAbs(int(s)));
            QVERIFY(layerPeak > 4000);
        }
        QVERIFY(Synth::music(Music::None).empty());
        QCOMPARE(Synth::musicForWorld(1), Music::Main);
        QCOMPARE(Synth::musicForWorld(5), Music::Void);
        QCOMPARE(Synth::musicForWorld(6), Music::Twins);
        QVERIFY(Synth::musicForWorld(2) != Synth::musicForWorld(3));
    }
};

QTEST_MAIN(TestExtras)
#include "test_extras.moc"
