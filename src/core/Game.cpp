#include "core/Game.h"
#include "art/Icons.h"
#include "systems/Leaderboard.h"
#include "systems/Progress.h"
#include "fx/Darkness.h"
#include "fx/Tethers.h"
#ifdef Q_OS_WASM
#include <emscripten.h>
#include <emscripten/val.h>
#endif
#ifdef THERANGE_GL
#include <QOpenGLWidget>
#include <QSurfaceFormat>
#endif
#include <cstdio>
#include <QDateTime>
#include <QApplication>
#include <QFont>
#include <QGraphicsRectItem>
#include <QLinearGradient>
#include <QGraphicsSimpleTextItem>
#include <QtMath>
#include <QKeyEvent>
#include <QPainterPath>
#include "art/Art.h"
#include "core/Balance.h"
#include "core/Frame.h"
#include "systems/Rules.h"
#include "entities/Boss.h"
#include "entities/Enemy.h"
#include "entities/EnemyShot.h"
#include "entities/Nuke.h"
#include "fx/FloatingText.h"
#include "fx/Sound.h"
#include "fx/Particle.h"
#include "entities/Player.h"
#include "entities/Projectile.h"
#include "entities/PowerUp.h"
#include <QGraphicsEllipseItem>
#include "fx/Dust.h"
#include "ui/Hud.h"
#include "ui/Overlay.h"
#include <QMouseEvent>
#include <QStringList>
#include <QRandomGenerator>
#include <QSettings>
#include <QGraphicsPixmapItem>
#include <QRadialGradient>
#include <QImage>
#include <QPainter>
#include <limits>

Game::Game(QWidget *parent) : QGraphicsView(parent), m_world(&m_scene)
{
    m_scene.setSceneRect(0, 0, Balance::kSceneWidth, Balance::kSceneHeight);
    m_background = Art::get("background").pixmap;
    // A phone going to its home screen (or a call) doesn't always take the
    // focus away: pause then too, and let go of every key and finger.
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        // Hidden or suspended: silent too (a window behind another still plays).
        Sound::setSuspended(state == Qt::ApplicationHidden || state == Qt::ApplicationSuspended);
        if (state == Qt::ApplicationActive)
            return;
        m_input.clear();
        m_touch.clear();
        if (m_screen == Screen::Playing)
            pause();
    });
    // Nothing in the scene needs Qt's spatial index; we do our own collisions.
    m_scene.setItemIndexMethod(QGraphicsScene::NoIndex);

    setScene(&m_scene);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setCacheMode(QGraphicsView::CacheBackground);
    setFocusPolicy(Qt::StrongFocus);
    setWindowTitle("TheRange");

    m_debug = m_scene.addSimpleText({});
    m_debug->setBrush(Qt::cyan);
    m_debug->setFont(QFont("monospace", 20));
    m_debug->setPos(Balance::kSceneWidth - 340, 20);
    m_debug->setZValue(1000);
    m_debug->setVisible(false);

    m_hud = std::make_unique<Hud>(&m_scene);
    m_overlay = std::make_unique<Overlay>(&m_scene);
    m_levelView = std::make_unique<LevelSelectView>(&m_scene);
    m_inventory = std::make_unique<InventoryView>(&m_scene);
    m_online = new OnlineScores(this);
    m_name = Leaderboard::cleanName(QSettings().value("online/name", "AAA").toString());
    m_online->count("visit");
#ifdef Q_OS_WASM
    m_rival = Challenge::parseRival(QString::fromStdString(emscripten::val::global("location")["search"].as<std::string>()),
                                    QDateTime::currentDateTimeUtc().date());
#endif
    viewport()->setMouseTracking(true);
    viewport()->setAttribute(Qt::WA_AcceptTouchEvents);

    m_tethers = new Tethers;
    m_tethers->setZValue(7.5);   // under the enemies (8)
    m_scene.addItem(m_tethers);
    m_flashItem = m_scene.addRect(m_scene.sceneRect(), QPen(Qt::NoPen), Qt::white);
    m_flashItem->setZValue(950);
    m_flashItem->setOpacity(0);
    // Red glow along the bottom when an enemy gets through.
    QLinearGradient red(0, Balance::kSceneHeight - 220, 0, Balance::kSceneHeight);
    red.setColorAt(0, QColor(255, 40, 60, 0));
    red.setColorAt(1, QColor(255, 40, 60, 170));
    m_escapeItem = m_scene.addRect(0, Balance::kSceneHeight - 220, Balance::kSceneWidth, 220, QPen(Qt::NoPen), red);
    m_escapeItem->setZValue(940);
    m_escapeItem->setOpacity(0);
    m_shieldItem = m_scene.addEllipse(0, 0, 0, 0, QPen(PowerUps::color(PowerKind::Shield), 6),
                                      QColor(120, 220, 255, 45));
    m_shieldItem->setZValue(11);
    m_shieldItem->setVisible(false);
    m_darkItem = new Darkness(m_scene.sceneRect(), Balance::kLightRadius);
    m_darkItem->setZValue(20);
    m_darkItem->setVisible(false);
    m_scene.addItem(m_darkItem);
    m_difficulty = difficultyFromKey(QSettings().value("difficulty").toString());
    loadBindings();
    {
        QSettings settings;
        Art::setSymbols(settings.value("symbols", false).toBool());
        Art::setSkin(settings.value("skin", 0).toInt());
        m_speedPercent = settings.value("gameSpeed", 100).toInt();
        if (m_speedPercent != 85 && m_speedPercent != 70)
            m_speedPercent = 100;
#ifdef Q_OS_WASM
        // A shake moves the whole view, so the browser repaints all of it
        // for every frame of the shake (30+ ms each): off unless chosen.
        const bool shakeDefault = false;
#else
        const bool shakeDefault = true;
#endif
        m_shakeOn = settings.value("shake", shakeDefault).toBool();
    }

#ifdef Q_OS_WASM
    // In the browser: add ?profile to the address to print frame timings.
    m_profile = m_profile || emscripten_run_script_int("location.search.indexOf('profile') >= 0 ? 1 : 0");
    m_testHooks = emscripten_run_script_int("new URLSearchParams(location.search).has('test') ? 1 : 0");
    // Qt draws on the CPU here: repainting the whole view every frame took
    // ~15 ms at 1280x720, repainting only what changed takes ~3-10 ms.
    // The page (web/index.html) also lowers the resolution on slow computers.
    setViewportUpdateMode(QGraphicsView::SmartViewportUpdate);
#endif
    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(1000 / Balance::kTargetFps);
    connect(&m_timer, &QTimer::timeout, this, &Game::tick);
}

Game::~Game()
{
    m_world.clear();   // entities delete their sprites before the scene goes
}

void Game::useVsync()
{
#ifdef THERANGE_GL
    auto *gl = new QOpenGLWidget;
    QSurfaceFormat format = gl->format();
    format.setSwapInterval(1);
    gl->setFormat(format);
    setViewport(gl);   // the view owns it
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    viewport()->setMouseTracking(true);
    viewport()->setAttribute(Qt::WA_AcceptTouchEvents);
    // After each frame is on screen, step the game and ask for the next one.
    connect(gl, &QOpenGLWidget::frameSwapped, this, [this] {
        tick();
        viewport()->update();
    });
    m_vsync = true;
    // Safety net: if no frame comes (window hidden), keep time moving slowly.
    m_timer.setInterval(250);
    disconnect(&m_timer, &QTimer::timeout, this, &Game::tick);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        if (m_clock.elapsed() > 200)
            viewport()->update();
    });
#endif
}

void Game::toggleFullScreen()
{
    const bool full = !isFullScreen();
    if (full) {
        showFullScreen();
    } else {
        showNormal();
        resize(1280, 720);
    }
    QSettings().setValue("fullscreen", full);
}

void Game::start()
{
    m_clock.start();
    m_timer.start();
    if (m_vsync)
        viewport()->update();   // the first frame starts the loop
#ifdef Q_OS_WASM
    // A phone or tablet (a finger is the main pointer): touch controls and
    // big menus from the start, not only after the first tap.
    if (emscripten_run_script_int("matchMedia('(pointer: coarse)').matches ? 1 : 0"))
        setTouchMode(true);
    m_webTouch = emscripten_run_script_int("globalThis.theRangeTouches ? 1 : 0");
#elif defined(Q_OS_ANDROID)
    setTouchMode(true);   // the Android app: a phone or tablet
#endif
    if (m_skipToBoss || m_bot || m_tutorialAtStart)
        startRun();   // tests and the autoplay demo skip the menu
    else if (m_openLevels)
        showLevels();
    else
        showMenu();
}

void Game::startRun()
{
    m_online->count("run");
    m_score = {};
    m_runTime = 0;
    m_bossAt = -1;
    m_level = m_startLevel;
    if (m_skipToBoss && !levelInfo(m_level).isBoss())
        m_level = bossLevelOf(m_level);   // --boss: this world's boss
    m_endless = false;
    m_upgrades.reset();
    m_nextUpgrade = 0;
    m_endlessTime = 0;
    const quint32 seed = m_daily ? levelSeed() : m_seed ? m_seed : QRandomGenerator::global()->generate();
    m_upgradeRng = QRandomGenerator(seed ^ 0xa5u);
    // Workshop perks: none in the daily (fair scores) or for the bot (the demo
    // and the balance numbers stay those of the plain game).
    m_perks = 0;
    if (!m_daily && !m_bot) {
        QSettings settings;
        const int stars = workshopStars();
        Perks perks(settings);
        for (int i = 0; i < kPerkCount; ++i)
            if (perks.active(Perk(i), stars))
                m_perks |= 1u << i;
    }
    startLevel(seed, ShipType::Speeder);
    // The first run (or one chosen from the menu) starts with the tutorial.
    const bool firstTime = !QSettings().value("tutorialDone", false).toBool();
    m_tutorial = Tutorial(!m_bot && !m_skipToBoss && !m_daily && m_level == 1 && (m_forceTutorial || firstTime));
    m_forceTutorial = false;
    m_combat->setEscapesHurt(!m_tutorial.active());   // learning is free
}

// The mode's numbers, adjusted for the level being played.
DifficultySettings Game::levelMode() const
{
    DifficultySettings mode = settingsFor(m_difficulty);
    const LevelInfo level = levelInfo(m_level);
    mode.enemySpeed *= level.enemySpeed;
    mode.spawnInterval *= level.spawnInterval;
    mode.bossDescentTime *= level.bossDescentTime;
    if (m_weekly) {
        bool dark = false;
        Challenge::applyTwist(Challenge::twistFor(m_weekStart), mode, dark);
    }
    return mode;
}

int Game::workshopStars() const
{
    QSettings settings;
    return LevelProgress(settings).totalStars() + Challenge::bonusStars(settings);
}

// Sets up a level: a fresh world, player at full health, waves, then its boss.
// The score (and run time) carry over between levels.
void Game::startLevel(quint32 seed, ShipType ship)
{
    m_world.clear();
    if (m_tethers)
        m_tethers->setLinks({}, 0);
    const DifficultySettings mode = levelMode();
    m_player = m_world.add(std::make_unique<Player>(Balance::playerArea(), mode.playerHealth + m_upgrades.extraHealth() + perkBonusHealth(),
                                                    mode.invulnTime), 10);
    m_player->setShip(ship);
    const LevelInfo &info = levelInfo(m_level);
    m_spawner = std::make_unique<Spawner>(seed, mode, info.mechanics);
    m_wind = info.mechanics & MechWind ? std::make_unique<Wind>(seed ^ 0x77e1u, Balance::kWindPush) : nullptr;
    m_heat = info.mechanics & MechHeat ? std::make_unique<Heat>() : nullptr;
    m_meteors = info.mechanics & MechMeteor ? std::make_unique<MeteorRain>(seed ^ 0x3c3cu, mode.spawnInterval) : nullptr;
    m_dark = info.mechanics & MechDark;
    if (m_weekly) {
        DifficultySettings unused = mode;
        Challenge::applyTwist(Challenge::twistFor(m_weekStart), unused, m_dark);
    }
    m_darkItem->setVisible(m_dark);
    m_windFx = 0;
    m_shieldPopupCooldown = 0;
    m_combat = std::make_unique<Combat>(seed ^ 0x9e3779b9u, mode);
    const LevelInfo &level = levelInfo(m_level);
    DifficultySettings fightMode = mode;
    if (!level.isBoss())
        fightMode.bossAfterKills = std::numeric_limits<int>::max();   // waves until the kill target
    else if (m_skipToBoss)
        fightMode.bossAfterKills = 0;
    m_fight = std::make_unique<BossFight>(fightMode);
    if (perkOn(int(Perk::PrimedNuke)))
        m_fight->setHeadStart(PerkEffect::kNukeHead);
    m_boss = nullptr;
    m_lastKills = m_score.kills;
    m_killsOffset = m_score.kills;   // this level's kills bring its boss
    m_score.combo.reset();
    m_tutorial = Tutorial(false);
    m_endTimer = 0;
    m_shake = 0;
    m_flash = 0;
    m_escapeFlash = 0;
    m_hitStop = 0;
    m_nukeRequested = false;
    m_lastMultiplier = 1;
    m_lastShip = m_player->ship();
    m_powerRng = QRandomGenerator(seed ^ 0x51ed27u);
    m_lastChain = 0;
    m_hintTime = 0;
    m_wrongPopupCooldown = 0;
    m_levelTime = 0;
    m_lastHurtBy.clear();
    m_bossPhase = 0;
    m_phaseBanner = 0;
    m_levelStartPoints = m_score.points;
    m_levelStartKills = m_score.kills;
    m_levelStartRicochets = m_score.ricochets;
    if (perkOn(int(Perk::OpeningShield)))
        m_player->giveShield(PerkEffect::kShieldSeconds);

    m_background = Art::get(level.background).pixmap;
    resetCachedContent();   // the background is cached by the view
    m_overlay->hide();
    m_hud->setVisible(true);
    applyUpgrades();
    m_hud->reset(m_player->maxHealth(), m_weekly ? QString("Weekly") : m_daily ? QString("Daily") : QString(mode.name), m_touchMode);
    m_hud->setBossName(level.bossName);
    m_hud->banner({});
    m_hud->tip({});
    m_hud->hint({});
    m_hud->progress({});
    m_levelView->hide();
    Sound::playMusic(Synth::musicForWorld(level.world));
    m_intensity = 0;
    Sound::setIntensity(0);
    m_input.clear();
    m_clock.restart();
    m_screen = Screen::Playing;
}

int Game::perkBonusHealth() const
{
    return perkOn(int(Perk::SpareHeart)) ? PerkEffect::kExtraHealth : 0;
}

void Game::startNextLevel()
{
    const ShipType ship = m_player->ship();
    ++m_level;
    startLevel(m_daily ? levelSeed() : QRandomGenerator::global()->generate(), ship);
}

quint32 Game::levelSeed() const
{
    return (m_weekly ? Challenge::weeklySeed(m_weekStart) : dailySeed(m_dailyDay)) ^ (quint32(m_level) * 0x9e3779b9u);
}

void Game::startDaily(QDate day)
{
    if (!m_daily)
        m_dailySavedMode = m_difficulty;
    m_daily = true;
    m_weekly = false;
    m_rivalRun = false;
    m_dailyDay = day.isValid() ? day : QDateTime::currentDateTimeUtc().date();
    m_difficulty = Difficulty::Normal;   // the same for everyone (not saved as your mode)
    m_startLevel = 1;                    // and from level 1, whatever you played last
    startRun();
}

void Game::startWeekly()
{
    if (!m_daily)
        m_dailySavedMode = m_difficulty;
    m_daily = true;
    m_weekly = true;
    m_rivalRun = false;
    m_dailyDay = QDateTime::currentDateTimeUtc().date();
    m_weekStart = Challenge::weekStart(m_dailyDay);
    m_difficulty = Difficulty::Normal;   // the same for everyone
    m_startLevel = 1;
    startRun();
}

void Game::leaveDaily()
{
    if (!m_daily)
        return;
    m_daily = false;
    m_weekly = false;
    m_rivalRun = false;
    m_difficulty = m_dailySavedMode;
}

void Game::tick()
{
    QElapsedTimer work;
    work.start();
#ifdef Q_OS_WASM
    // The page counts the game's frames to choose its resolution (index.html).
    EM_ASM(globalThis.theRangeTicks = (globalThis.theRangeTicks | 0) + 1);
#endif
    const qint64 gapNs = m_clock.nsecsElapsed();
    const double real = qMin(m_clock.restart() / 1000.0, Balance::kMaxFrameDt);
    if (m_profile) {
        const double gap = gapNs / 1e6;
        m_profGapSum += gap;
        m_profMaxGap = qMax(m_profMaxGap, gap);
        m_profLate += gap > 20.0;
        ++m_profFrames;
    }
    const double dt = m_screen == Screen::Playing && !m_bot ? real * m_speedPercent / 100.0 : real;
    m_time += dt;
    applyTouch();
    if (!m_bot) {
        const QSet<Action> pad = padActions(m_pad.poll());
        m_input.setDeviceActions(Input::Pad, pad);
        if (!pad.isEmpty())
            m_padActive = true;
    }
    if (m_inventory->isVisible() && !isInventoryScreen())
        m_inventory->hide();   // left for another screen
    if (m_screen == Screen::Playing)
        tickPlaying(dt);
    else
        tickMenu();
    updateDebugText(dt);
    runTestHooks();
    m_input.endFrame();
    if (m_profile) {
        const double tickMs = work.nsecsElapsed() / 1e6;
        m_profTick += tickMs;
        if (tickMs > 12.0)
            std::fprintf(stderr, "slow tick %.1f ms at t=%.2f\n", tickMs, m_time);
        if (!m_profileClock.isValid())
            m_profileClock.start();
        if (m_profileClock.elapsed() > 2000 && m_profFrames > 0) {
            std::fprintf(stderr, "frames %d  gap avg %.1f max %.1f ms  late(>20ms) %d  tick %.2f ms  paint %.2f ms (%d)\n",
                         m_profFrames, m_profGapSum / m_profFrames, m_profMaxGap, m_profLate,
                         m_profTick / m_profFrames, m_profPaints ? m_profPaint / m_profPaints : 0.0, m_profPaints);
            m_profFrames = m_profPaints = m_profLate = 0;
            m_profTick = m_profPaint = m_profMaxGap = m_profGapSum = 0;
            m_profileClock.restart();
        }
    }
}

void Game::tickPlaying(double dt)
{
    if (m_input.pressed(Action::Pause)) {
        pause();
        return;
    }

    const auto stage = m_fight->stage();
    if (stage == BossFight::Stage::Won || stage == BossFight::Stage::Lost) {
        m_endTimer -= dt;
        if (m_endTimer <= 0) {
            showEnd();
            return;
        }
    } else {
        m_runTime += dt;
        m_levelTime += dt;
    }

    driveBot(dt);
    // Remembered across hit-stop frames, so a press in the freeze isn't lost.
    if (m_input.pressed(Action::Nuke))
        m_nukeRequested = true;
    if (m_input.pressed(Action::Mute))
        Sound::setMuted(!Sound::muted());
    if (m_player->ship() != m_lastShip) {
        if (m_runTime > 0) {
            Sound::play(Sfx::Switch);
            // A quick ring in the new colour: you see the switch without looking at the HUD.
            const QColor c = shipColor(m_player->ship());
            m_combat->ring(m_world, m_player->center(), c, 110, 2.0, 0.28);
            m_combat->burst(m_world, m_player->center(), c.lighter(130), 8, 260, 12);
        }
        m_lastShip = m_player->ship();
    }

    // Hit-stop: a few frames of freeze sell the weight of a big hit.
    if (m_hitStop > 0) {
        m_hitStop -= dt;
        updateOverlay(dt);
        return;
    }
    m_score.combo.update(dt);
    m_tutorial.update(dt);
    if (m_tutorial.finishedThisFrame()) {
        if (!m_bot)
            QSettings().setValue("tutorialDone", true);
        if (!m_boss)
            m_combat->setEscapesHurt(true);
    }

    // Game over freezes the action (only explosions and text keep moving);
    // victory lets everything play out.
    if (stage == BossFight::Stage::Lost) {
        const Frame frame{m_input, m_player->center()};
        for (Particle *p : m_world.all<Particle>())
            p->update(dt, frame);
        for (FloatingText *t : m_world.all<FloatingText>())
            t->update(dt, frame);
        for (const auto &e : m_world.entities())
            e->syncSprite();
        m_world.sweep();
    } else {
        runHazards(dt);
        m_world.update(dt, Frame{m_input, m_player->center()});
        runEnemies();
        fire();
        fireNuke();
        const bool waves = m_fight->stage() == BossFight::Stage::Waves;
        if (m_fight->update(dt, m_score.kills - m_killsOffset))
            spawnBoss();
        if (waves && m_fight->stage() == BossFight::Stage::Warning) {
            Sound::play(Sfx::BossWarning);
            Sound::playMusic(Music::Boss);
        }
        if (m_fight->stage() == BossFight::Stage::Endless) {
            // Endless: more enemies, and faster, the longer you last.
            m_endlessTime += dt;
            m_spawner->setPace(qMax(Balance::kEndlessMinPace, 1.0 - m_endlessTime / Balance::kEndlessRampTime));
        }
        if (m_fight->spawnsWaves())
            spawnEnemies(dt);
        runBoss();
        const int healthBefore = m_player->health();
        const Score before = m_score;
        const CombatEvents ev = m_combat->resolve(m_world, *m_player, m_score);
        if (m_player->health() < healthBefore)   // for "lost to ..." on the end screen
            m_lastHurtBy = m_score.hurtByOrbs > before.hurtByOrbs         ? (m_boss ? "a boss orb" : "an orb of another colour")
                         : m_score.hurtByEnemies > before.hurtByEnemies   ? "an enemy that touched you"
                                                                          : "an enemy that reached the ground";
        m_fight->addKills(m_score.kills - m_lastKills);
        m_fight->addAbsorbs(ev.absorbed * m_upgrades.absorbFactor());
        m_lastKills = m_score.kills;
        react(ev);
        splitEnemies(ev);
        dropPowerUp(ev);
        if (!m_tutorial.active() && m_score.kills >= Upgrades::killsFor(m_nextUpgrade)
            && stage != BossFight::Stage::Won && stage != BossFight::Stage::Lost && m_player->health() > 0) {
            offerUpgrade();
            if (m_screen == Screen::Choosing)
                return;
        }
        collectPowerUps();
        // A wave level is cleared by its kill target.
        const LevelInfo &level = levelInfo(m_level);
        if (!level.isBoss() && m_fight->stage() == BossFight::Stage::Waves && !m_tutorial.active()
            && m_score.kills - m_killsOffset >= level.killTarget && m_player->health() > 0)
            clearLevel();
        spawnStepDust();
        if (m_boss && m_boss->isDead())
            m_boss = nullptr;   // the World deletes it in sweep()
        m_world.sweep();
    }

    const auto now = m_fight->stage();
    if (now != BossFight::Stage::Won && now != BossFight::Stage::Lost && m_player->health() <= 0) {
        explodePlayer();
        endRun(false);
    }

    m_hud->update(*m_player, m_score);
    updateOverlay(dt);
    updateIntensity(dt);
}

// Adaptive music: the drum layer comes in as the screen fills up, as health
// runs low and in the boss fight, and fades out when things calm down.
void Game::updateIntensity(double dt)
{
    double target = 0;
    if (m_fight->stage() == BossFight::Stage::Waves || m_fight->stage() == BossFight::Stage::Endless
        || m_fight->stage() == BossFight::Stage::Fight) {
        target += 0.5 * qMin(1.0, m_world.all<Enemy>().size() / 10.0);
        target += 0.5 * (1.0 - double(m_player->health()) / qMax(1, m_player->maxHealth()));
        if (m_boss)
            target += 0.3 + 0.15 * m_bossPhase;
        if (m_endless)
            target += 0.3;
    }
    target = qBound(0.0, target, 1.0);
    // Up quickly, down slowly.
    const double rate = target > m_intensity ? 2.0 : 0.4;
    m_intensity += (target - m_intensity) * qMin(1.0, dt * rate);
    Sound::setIntensity(m_intensity);
}

void Game::clearLevel()
{
    // Whatever is still flying goes up in sparks: the level is over.
    for (Enemy *e : m_world.all<Enemy>()) {
        m_combat->burst(m_world, e->center(), QColor(255, 220, 60), 14, 460, 16);
        e->kill();
    }
    for (EnemyShot *o : m_world.all<EnemyShot>())
        o->kill();
    m_combat->ring(m_world, m_player->center(), QColor(255, 230, 120), 160, 6.0, 0.6);
    m_flash = 0.25;
    endRun(true);
    m_endTimer = Balance::kLevelClearTime;
}

void Game::startEndless()
{
    m_fight->startEndless();
    m_endless = true;
    m_endlessTime = 0;
    m_player->restoreHealth();   // a reward for beating the boss
    m_combat->setEscapesHurt(true);
    m_overlay->hide();
    m_hud->banner({});
    m_input.clear();
    m_clock.restart();
    m_screen = Screen::Playing;
    Sound::playMusic(Music::Boss);
}

void Game::setDifficulty(Difficulty d)
{
    m_difficulty = d;
    QSettings().setValue("difficulty", difficultyKey(d));
}

void Game::fire()
{
    if (!m_player->firedThisFrame())
        return;
    m_world.add(std::make_unique<Projectile>(m_player->ship(), m_player->muzzle()), 9)
        ->setPierce(m_upgrades.pierce());
    const Sfx shots[] = {Sfx::ShootSpeeder, Sfx::ShootBomber, Sfx::ShootDestroyer};
    Sound::play(shots[int(m_player->ship())]);
    // Muzzle flash.
    Particle::Spec spec;
    spec.color = shipColor(m_player->ship());
    spec.size = 46;
    spec.endScale = 0.3;
    spec.lifetime = 0.09;
    m_world.add(std::make_unique<Particle>(m_player->muzzle(), QPointF(), spec), 11);
}

void Game::spawnEnemies(double dt)
{
    double speed = levelMode().enemySpeed;
    if (m_endless)
        speed *= 1.0 + qMin(Balance::kEndlessMaxSpeedUp, m_endlessTime / Balance::kEndlessRampTime);
    std::vector<Spawner::Spawn> spawns = m_spawner->update(dt);
    if (m_tutorial.active()) {
        std::vector<Spawner::Spawn> kept;
        for (auto s : spawns) {
            // One kind at a time, and only a couple on screen.
            s = Spawner::Spawn{m_tutorial.kind(), s.x, s.random01};
            s.color = s.second = counterOf(s.kind);
            int alive = 0;
            for (Enemy *e : m_world.all<Enemy>())
                alive += e->kind() == s.kind;
            if (alive < 2)
                kept.push_back(s);
        }
        spawns = kept;
    }
    spawnBatch(spawns, speed);
}

void Game::spawnBatch(const std::vector<Spawner::Spawn> &spawns, double speed)
{
    QHash<int, Enemy *> generators, twins;
    for (const auto &s : spawns) {
        const EnemySpec spec{s.kind, s.trait, s.color, s.second};
        const double half = s.trait == Trait::Plain ? Balance::enemy(s.kind).size.height() / 2
                                                    : Balance::traitStats(s.trait, s.kind).size / 2;
        Enemy *e = m_world.add(makeEnemy(spec, QPointF(s.x, -half - s.dy), s.random01, speed), 8);
        if (s.trait == Trait::Generator)
            generators.insert(s.group, e);
        if (s.trait == Trait::Escort) {
            if (Enemy *g = generators.value(s.group)) {
                e->setGuard(g->serial(), g->color());
                e->setShielded(true);
            }
        }
        if (s.trait == Trait::Twin) {   // the second of a pair links both
            if (Enemy *t = twins.take(s.group)) {
                e->setPartner(t->serial(), t->color());
                t->setPartner(e->serial(), e->color());
            } else {
                twins.insert(s.group, e);
            }
        }
    }
}

void Game::runEnemies()
{
    QSet<quint64> alive;
    QHash<quint64, Enemy *> bySerial;
    for (Enemy *e : m_world.all<Enemy>()) {
        alive.insert(e->serial());
        bySerial.insert(e->serial(), e);
    }
    // Linked pairs: a tether between the two, drawn once per pair.
    std::vector<Tethers::Link> links;
    for (Enemy *e : m_world.all<Enemy>()) {
        Enemy *o = bySerial.value(e->partner());
        if (!o || e->serial() > o->serial())
            continue;
        const double down = qMax(e->dormant01(), o->dormant01());
        links.push_back({e->center(), o->center(), shipColor(e->color()), shipColor(o->color()), down});
    }
    m_tethers->setLinks(std::move(links), m_runTime);
    for (Enemy *e : m_world.all<Enemy>()) {
        if (e->wokeThisFrame()) {   // the other one of its pair wasn't killed in time
            m_combat->ring(m_world, e->center(), shipColor(e->color()), 80, 2.6, 0.35);
            m_world.add(std::make_unique<FloatingText>(e->center() - QPointF(0, 70), QString("TOO SLOW"),
                                                       shipColor(e->color()).lighter(130), 36), 13);
        }
        // Shooters: a glow, then an orb of their colour.
        if (e->startedWindupThisFrame()) {
            Particle::Spec spec;
            spec.color = shipColor(e->color());
            spec.size = 34;
            spec.endScale = 2.6;
            spec.lifetime = Balance::kShooterWindup;
            spec.drag = 0;
            m_world.add(std::make_unique<Particle>(e->center() + QPointF(0, e->size().height() * 0.3), QPointF(), spec), 12);
        }
        for (const auto &s : e->takeShots())
            m_world.add(std::make_unique<EnemyShot>(s.from, s.velocity, s.color), m_dark ? 21 : 11);
        // Escorts: shielded while their generator lives.
        if (e->guard() != 0)
            e->setShielded(alive.contains(e->guard()));
        // Darkness: the colour shows only inside the light.
        e->setHidden(m_dark && !inLight(e->center(), m_player->center(), Balance::kLightRadius));
    }
}

void Game::splitEnemies(const CombatEvents &ev)
{
    const double speed = levelMode().enemySpeed;
    for (const auto &s : ev.splits) {
        for (int side : {-1, 1}) {
            const EnemySpec spec{EnemyKind::Small, Trait::Spawnling, s.color, s.color};
            const QPointF at(qBound(80.0, s.at.x() + side * 50, Balance::kSceneWidth - 80), s.at.y());
            m_world.add(makeEnemy(spec, at, side < 0 ? 0.2 : 0.8, speed), 8);
        }
        m_combat->ring(m_world, s.at, shipColor(s.color), 100, 2.4, 0.3);
    }
}

void Game::runHazards(double dt)
{
    const bool live = m_fight->stage() != BossFight::Stage::Won;
    // Wind: arrows first, then a gust that pushes you (and the snow / ash).
    if (m_wind) {
        m_wind->update(dt);
        m_player->setPush(QPointF(live ? m_wind->push() : 0, 0));
        m_windFx -= dt;
        if (m_windFx <= 0) {
            auto *rng = QRandomGenerator::global();
            const int dir = m_wind->direction();
            if (m_wind->phase() == Wind::Phase::Warning) {
                m_windFx = 0.3;
                const double x = dir > 0 ? 160 : Balance::kSceneWidth - 160;
                m_world.add(std::make_unique<FloatingText>(QPointF(x, Balance::kPlayerAreaTop - 60 + rng->bounded(200)),
                                                           dir > 0 ? QString(">>>") : QString("<<<"),
                                                           QColor(220, 240, 255), 56), 13);
            } else if (m_wind->phase() == Wind::Phase::Gust) {
                m_windFx = 0.02 + 0.08 * (1.0 - qAbs(m_wind->push()) / Balance::kWindPush);
                Particle::Spec spec;
                spec.color = QColor(235, 245, 255);
                spec.size = 10 + rng->bounded(10);
                spec.endScale = 0.6;
                spec.lifetime = 1.2;
                spec.drag = 0;
                const double x = dir > 0 ? -20 : Balance::kSceneWidth + 20;
                m_world.add(std::make_unique<Particle>(QPointF(x, 80 + rng->bounded(1000)),
                                                       QPointF(dir * (1300 + rng->bounded(500)), 60 + rng->bounded(80)), spec), 12);
            } else {
                m_windFx = 0.1;
            }
        }
    } else {
        m_player->setPush({});
    }
    // Overheat: the gun of each character heats while it fires.
    if (m_heat) {
        const ShipType ship = m_player->ship();
        m_heat->update(dt, ship, m_input.held(Action::Fire));
        m_player->setFireLocked(m_heat->overheated(ship));
        if (m_heat->overheatedThisFrame()) {
            Sound::play(Sfx::Ricochet);
            m_world.add(std::make_unique<FloatingText>(m_player->center() - QPointF(0, 110), QString("OVERHEATED"),
                                                       QColor(255, 90, 70), 44), 13);
            m_combat->burst(m_world, m_player->muzzle(), QColor(255, 120, 60), 10, 300, 14);
        }
    } else {
        m_player->setFireLocked(false);
    }
    // Meteors: a mark on the ground in the rock's colour, then the rock.
    if (m_meteors && live) {
        for (const auto &m : m_meteors->update(dt)) {
            const double fall = (Balance::kSceneHeight - 120 + 60) / Balance::kMeteorSpeed;
            Particle::Spec mark;
            mark.color = shipColor(m.color);
            mark.size = 70;
            mark.endScale = 2.4;
            mark.lifetime = fall;
            mark.drag = 0;
            mark.ring = true;
            m_world.add(std::make_unique<Particle>(QPointF(m.x, Balance::kSceneHeight - 90), QPointF(), mark), 6);
            Particle::Spec glow = mark;
            glow.ring = false;
            glow.size = 90;
            glow.endScale = 1.6;
            m_world.add(std::make_unique<Particle>(QPointF(m.x, Balance::kSceneHeight - 90), QPointF(), glow), 6);
            m_world.add(std::make_unique<EnemyShot>(QPointF(m.x, -60), QPointF(0, Balance::kMeteorSpeed), m.color, true),
                        m_dark ? 21 : 11);
        }
    }
}

void Game::spawnBoss()
{
    const DifficultySettings mode = settingsFor(m_difficulty);
    QRandomGenerator rng(quint32(m_score.points) * 2654435761u + quint32(m_runTime * 1000));
    const double x = 400 + rng.bounded(1120);
    const LevelInfo level = levelInfo(m_level);
    m_boss = m_world.add(std::make_unique<Boss>(mode.bossNukes + Balance::bossExtraNukes(level.bossVariant), levelMode(), rng.generate(), x, level.bossVariant,
                                                QString(level.bossSprite)), 7);
    m_shake = 10;
    m_bossAt = m_runTime;
    m_combat->setEscapesHurt(false);
}

void Game::runBoss()
{
    if (!m_boss || m_boss->isDead())
        return;
    const double speed = levelMode().enemySpeed;
    m_boss->setMinionCount(int(m_world.all<Enemy>().size()));
    QHash<int, Enemy *> twins;
    for (const auto &s : m_boss->takeSummons()) {
        Enemy *e = m_world.add(makeEnemy({s.kind, s.trait, s.color, s.second}, s.at, s.random01, speed), 8);
        if (s.group == 0)
            continue;
        if (Enemy *t = twins.take(s.group)) {   // Gemini's linked pairs
            e->setPartner(t->serial(), t->color());
            t->setPartner(e->serial(), e->color());
        } else {
            twins.insert(s.group, e);
        }
    }
    for (const auto &s : m_boss->takeShots())
        m_world.add(std::make_unique<EnemyShot>(s.from, s.velocity, s.color), m_dark ? 21 : 11);
    if (m_boss->startedWindupThisFrame()) {
        Sound::play(Sfx::BossCharge);
        // A growing glow at its mouth: the warning before every attack.
        Particle::Spec spec;
        spec.color = QColor(255, 70, 90);
        spec.size = 50;
        spec.endScale = 3.2;
        spec.lifetime = Balance::kBossWindup;
        spec.drag = 0;
        m_world.add(std::make_unique<Particle>(m_boss->mouth(), QPointF(), spec), 11);
        // And the colours of what is coming, in a row under it.
        const auto colours = m_boss->upcomingColors();
        for (size_t i = 0; i < colours.size(); ++i) {
            Particle::Spec c;
            c.color = shipColor(colours[i]);
            c.size = 30;
            c.endScale = 1.8;
            c.lifetime = Balance::kBossWindup;
            c.drag = 0;
            const QPointF at = m_boss->mouth() + QPointF((double(i) - (colours.size() - 1) / 2.0) * 70, 70);
            m_world.add(std::make_unique<Particle>(at, QPointF(), c), 12);
        }
    }
    // A new phase is announced: the fight changes, so say how.
    if (m_boss->phase() != m_bossPhase) {
        if (m_bossPhase > 0) {
            m_phaseBanner = Balance::kPhaseBannerTime;
            Sound::play(Sfx::BossWarning);
            m_shake = qMax(m_shake, 18.0);
            m_combat->ring(m_world, m_boss->center(), QColor(255, 90, 110), 200, 6.0, 0.6);
        }
        m_bossPhase = m_boss->phase();
    }
    if (m_boss->reachedLine())
        endRun(false);
}

void Game::setAutoplay(double skill, quint32 seed)
{
    m_bot = skill > 0 ? std::make_unique<Bot>(seed, skill) : nullptr;
}

QString Game::debugLine() const
{
    if (!m_player)
        return {};
    QString out = QString("P(%1,%2 %3)").arg(int(m_player->center().x())).arg(int(m_player->center().y()))
                      .arg(shipName(m_player->ship())[0]);
    for (Enemy *e : m_world.all<Enemy>())
        out += QString(" %1(%2,%3)").arg(enemyName(e->kind())[0]).arg(int(e->center().x())).arg(int(e->center().y()));
    for (EnemyShot *o : m_world.all<EnemyShot>())
        out += QString(" o(%1,%2)").arg(int(o->center().x())).arg(int(o->center().y()));
    if (m_boss)
        out += QString(" BOSS(%1,%2 hp%3) nukes%4").arg(int(m_boss->center().x())).arg(int(m_boss->center().y()))
                   .arg(m_boss->hp()).arg(m_fight->nukes());
    return out;
}

int Game::health() const
{
    return m_player ? m_player->health() : 0;
}

void Game::driveBot(double dt)
{
    if (!m_bot || !m_player)
        return;
    Bot::Seen s;
    s.player = m_player->center();
    s.ship = m_player->ship();
    s.playerSpeed = Balance::ship(m_player->ship()).speed;
    s.playerRadius = m_player->hitbox().width() / 2;
    QSet<quint64> dormant;
    for (Enemy *e : m_world.all<Enemy>())
        if (e->isDormant())
            dormant.insert(e->serial());
    for (Enemy *e : m_world.all<Enemy>())
        s.enemies.push_back({e->center(), e->velocity(), e->kind(), e->size().width() * 0.35, e->serial(),
                             e->hidden() && !e->windingUp() ? -1 : int(e->color()), e->shielded() || e->isDormant(),
                             dormant.contains(e->partner())});
    if (m_heat)
        for (int i = 0; i < 3; ++i)
            s.overheated[i] = m_heat->overheated(ShipType(i));
    for (EnemyShot *o : m_world.all<EnemyShot>())
        s.orbs.push_back({o->center(), o->velocity(), EnemyKind::Boss, o->size().width() * 0.35, 0, int(o->color())});
    if (m_boss && !m_boss->isDead() && !m_boss->entering())
        s.boss = m_boss->center();
    s.nukes = m_fight->nukes();
    m_bot->drive(m_input, s, dt);
}

void Game::fireNuke()
{
    const bool requested = m_nukeRequested;
    m_nukeRequested = false;
    if (requested && m_fight->useNuke()) {
        m_world.add(std::make_unique<Nuke>(m_player->muzzle()), 9);
        ++m_score.nukesFired;
        Sound::play(Sfx::NukeLaunch);
        m_shake = qMax(m_shake, 6.0);
    }
}

void Game::endRun(bool won)
{
    Sound::playMusic(Music::None);
    Sound::play(won ? Sfx::Victory : Sfx::GameOver);
    if (won) {
        m_fight->win();
        m_endTimer = Balance::kVictoryTime;
    } else {
        m_fight->lose();
        m_endTimer = Balance::kGameOverTime;
    }
}

void Game::updateDebugText(double dt)
{
    m_fpsAccum += dt;
    ++m_fpsFrames;
    if (m_fpsAccum >= 0.5) {
        m_fps = qRound(m_fpsFrames / m_fpsAccum);
        m_fpsAccum = 0;
        m_fpsFrames = 0;
    }
    if (m_debug->isVisible())
        m_debug->setText(QString("FPS %1\nentities %2\nspawn every %3 s\nkills %4  ricochets %5  escaped %6")
                             .arg(m_fps)
                             .arg(m_world.entities().size())
                             .arg(m_spawner ? m_spawner->interval() : 0.0, 0, 'f', 2)
                             .arg(m_score.kills).arg(m_score.ricochets).arg(m_score.escaped));
}

// ---- Upgrades ----------------------------------------------------------------

void Game::applyUpgrades()
{
    m_player->setCooldownFactor(m_upgrades.cooldownFactor());
    m_player->setSpeedFactor(m_upgrades.speedFactor());
    m_score.combo.setBonus(m_upgrades.comboWindowBonus()
                           + (perkOn(int(Perk::LongFuse)) ? PerkEffect::kComboBonus : 0.0));
    m_combat->setChainFactor(m_upgrades.chainFactor());
    m_combat->setForgiving(m_upgrades.forgiving());
}

// At a kill milestone the action stops and you pick 1 of 3.
void Game::offerUpgrade()
{
    m_offer = m_upgrades.offer(m_upgradeRng);
    ++m_nextUpgrade;
    if (m_offer.empty())
        return;
    if (m_bot) {   // the bot (and the balance tool) take the first
        chooseUpgrade(0);
        return;
    }
    m_screen = Screen::Choosing;
    m_input.clear();
    std::vector<MenuModel::Option> options;
    QList<InventoryTile> tiles;
    for (size_t i = 0; i < m_offer.size(); ++i) {
        const UpgradeInfo info = Upgrades::info(m_offer[i]);
        const int have = m_upgrades.stacks(m_offer[i]);
        options.push_back({OptUpgrade0 + int(i), info.name});
        InventoryTile tile;
        tile.icon = Icons::upgrade(m_offer[i]);
        tile.name = info.name;
        if (info.maxStacks > 1)
            tile.badge = QString("%1 / %2").arg(have + 1).arg(info.maxStacks);
        tile.badgeColor = QColor(255, 210, 120);
        tile.detail = QString("%1: %2").arg(info.name, info.text);
        tile.detail2 = m_touchMode ? QString("tap to take it") : QString("%1 or Enter to take it").arg(i + 1);
        tiles << tile;
    }
    m_menu = MenuModel(std::move(options));
    m_overlay->hide();
    m_inventoryColumns = int(tiles.size());
    m_inventory->show("CHOOSE AN UPGRADE", QColor(255, 220, 90), "one of three, for the rest of this run", tiles,
                      m_inventoryColumns, 0, false);
    m_hud->tip({});
    m_hud->hint({});
    Sound::play(Sfx::Combo);
}

void Game::chooseUpgrade(int i)
{
    if (i < 0 || i >= int(m_offer.size()))
        return;
    const Upgrade u = m_offer[size_t(i)];
    m_upgrades.take(u);
    if (u == Upgrade::ThickSkin) {
        m_player->addMaxHealth(1);
        m_hud->reset(m_player->maxHealth(), m_weekly ? QString("Weekly") : m_daily ? QString("Daily") : QString(levelMode().name), m_touchMode);
    }
    applyUpgrades();
    m_offer.clear();
    if (m_screen == Screen::Choosing) {
        m_screen = Screen::Playing;
        m_overlay->hide();
        m_inventory->hide();
        m_input.clear();
        m_clock.restart();
    }
}
