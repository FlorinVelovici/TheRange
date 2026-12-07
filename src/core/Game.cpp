#include "core/Game.h"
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

Game::Game(QWidget *parent) : QGraphicsView(parent), m_world(&m_scene)
{
    m_scene.setSceneRect(0, 0, Balance::kSceneWidth, Balance::kSceneHeight);
    m_background = Art::get("background").pixmap;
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
    viewport()->setMouseTracking(true);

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
    m_difficulty = difficultyFromKey(QSettings().value("difficulty").toString());
    loadBindings();

    m_timer.setTimerType(Qt::PreciseTimer);
    m_timer.setInterval(1000 / Balance::kTargetFps);
    connect(&m_timer, &QTimer::timeout, this, &Game::tick);
}

Game::~Game()
{
    m_world.clear();   // entities delete their sprites before the scene goes
}

void Game::start()
{
    m_clock.start();
    m_timer.start();
    if (m_skipToBoss || m_bot || m_tutorialAtStart)
        startRun();   // tests and the autoplay demo skip the menu
    else
        showMenu();
}

void Game::startRun()
{
    m_score = {};
    m_runTime = 0;
    m_bossAt = -1;
    m_level = m_startLevel;
    m_endless = false;
    m_endlessTime = 0;
    const quint32 seed = m_seed ? m_seed : QRandomGenerator::global()->generate();
    startLevel(seed, ShipType::Speeder);
    // The first run (or one chosen from the menu) starts with the tutorial.
    const bool firstTime = !QSettings().value("tutorialDone", false).toBool();
    m_tutorial = Tutorial(!m_bot && !m_skipToBoss && (m_forceTutorial || firstTime));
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
    return mode;
}

// Sets up a level: a fresh world, player at full health, waves, then its boss.
// The score (and run time) carry over between levels.
void Game::startLevel(quint32 seed, ShipType ship)
{
    m_world.clear();
    const DifficultySettings mode = levelMode();
    m_player = m_world.add(std::make_unique<Player>(Balance::playerArea(), mode.playerHealth, mode.invulnTime), 10);
    m_player->setShip(ship);
    m_spawner = std::make_unique<Spawner>(seed, mode);
    m_combat = std::make_unique<Combat>(seed ^ 0x9e3779b9u, mode);
    DifficultySettings fightMode = mode;
    if (m_skipToBoss)
        fightMode.bossAfterKills = 0;
    m_fight = std::make_unique<BossFight>(fightMode);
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

    const LevelInfo level = levelInfo(m_level);
    m_background = Art::get(level.background).pixmap;
    resetCachedContent();   // the background is cached by the view
    m_overlay->hide();
    m_hud->setVisible(true);
    m_hud->reset(mode.playerHealth, mode.name);
    m_hud->setBossName(level.bossName);
    m_hud->banner({});
    m_hud->tip({});
    m_hud->hint({});
    Sound::playMusic(Music::Main);
    m_input.clear();
    m_clock.restart();
    m_screen = Screen::Playing;
}

void Game::startNextLevel()
{
    const ShipType ship = m_player->ship();
    ++m_level;
    startLevel(QRandomGenerator::global()->generate(), ship);
}

void Game::tick()
{
    const double dt = qMin(m_clock.restart() / 1000.0, Balance::kMaxFrameDt);
    m_time += dt;
    if (m_screen == Screen::Playing)
        tickPlaying(dt);
    else
        tickMenu();
    updateDebugText(dt);
    m_input.endFrame();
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
        m_world.update(dt, Frame{m_input, m_player->center()});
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
        const CombatEvents ev = m_combat->resolve(m_world, *m_player, m_score);
        m_fight->addKills(m_score.kills - m_lastKills);
        m_lastKills = m_score.kills;
        react(ev);
        dropPowerUp(ev);
        collectPowerUps();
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
}

// ---- Menus ------------------------------------------------------------------

QString Game::modeLabel() const
{
    return QString("Mode:   <  %1  >").arg(QString(settingsFor(m_difficulty).name).toUpper());
}

void Game::tickMenu()
{
    // The autoplay demo plays again by itself after a few seconds.
    if (m_bot && m_screen == Screen::Ended && m_time - m_endedAt > 4.0) {
        startRun();
        return;
    }
    if (m_input.pressed(Action::Up)) {
        m_menu.move(-1);
        Sound::play(Sfx::MenuMove);
    }
    if (m_input.pressed(Action::Down)) {
        m_menu.move(1);
        Sound::play(Sfx::MenuMove);
    }
    if (m_input.pressed(Action::Mute))
        Sound::setMuted(!Sound::muted());

    if (m_screen == Screen::Menu) {
        int step = 0;
        if (m_menu.selectedId() == OptMode)
            step = int(m_input.pressed(Action::Right)) - int(m_input.pressed(Action::Left));
        if (step != 0)
            Sound::play(Sfx::MenuMove);
        if (step != 0)
            setDifficulty(Difficulty((int(m_difficulty) + step + kDifficultyCount) % kDifficultyCount));
        for (auto [action, mode] : {std::pair{Action::ModeEasy, Difficulty::Easy},
                                    std::pair{Action::ModeNormal, Difficulty::Normal},
                                    std::pair{Action::ModeHard, Difficulty::Hard}})
            if (m_input.pressed(action))
                setDifficulty(mode);
        m_menu.setLabel(OptMode, modeLabel());
    }
    if (m_screen == Screen::Settings) {
        const int step = int(m_input.pressed(Action::Right)) - int(m_input.pressed(Action::Left));
        const int id = m_menu.selectedId();
        if (step != 0 && id == OptMusicVolume)
            Sound::setMusicVolume(Sound::musicVolume() + step);
        if (step != 0 && id == OptEffectsVolume) {
            Sound::setEffectsVolume(Sound::effectsVolume() + step);
            Sound::play(Sfx::ShootBomber);   // hear the new level
        }
        m_menu.setLabel(id, settingsLabel(id));
    }
    m_overlay->refresh(m_menu);

    // Space fires during play and confirms in menus: on the end screen, wait a
    // moment so a player still firing doesn't press "Play again" by accident.
    const bool confirmLocked = m_screen == Screen::Ended && m_time - m_endedAt < Balance::kEndInputLock;
    if (m_input.pressed(Action::Confirm) && !confirmLocked) {
        activate(m_menu.selectedId());
    } else if (m_input.pressed(Action::Back)) {
        switch (m_screen) {
        case Screen::Paused:       activate(OptResume); break;
        case Screen::Instructions:
        case Screen::Records:
        case Screen::Settings:     activate(OptBack); break;
        case Screen::Ended:        activate(OptMainMenu); break;
        case Screen::Menu:
        case Screen::Playing:      break;
        }
    }
}

void Game::activate(int option)
{
    Sound::play(Sfx::MenuSelect);
    m_input.clear();   // the key that chose this must not also act on the next screen
    switch (option) {
    case OptPlay:
    case OptRestart:      startRun(); break;
    case OptTutorial:     m_forceTutorial = true; startRun(); break;
    case OptEndless:      startEndless(); break;
    case OptNextLevel:    startNextLevel(); break;
    case OptMode:         setDifficulty(Difficulty((int(m_difficulty) + 1) % kDifficultyCount));
                          m_menu.setLabel(OptMode, modeLabel());
                          m_overlay->refresh(m_menu);
                          break;
    case OptInstructions: showInstructions(); break;
    case OptRecords:      showRecords(); break;
    case OptExit:         close(); break;
    case OptResume:       resume(); break;
    case OptMainMenu:     showMenu(); break;
    case OptSettings:     showSettings(); break;
    case OptMusicVolume:  Sound::setMusicVolume(Sound::musicVolume() >= 10 ? 0 : Sound::musicVolume() + 1);
                          m_menu.setLabel(option, settingsLabel(option));
                          m_overlay->refresh(m_menu);
                          break;
    case OptEffectsVolume: Sound::setEffectsVolume(Sound::effectsVolume() >= 10 ? 0 : Sound::effectsVolume() + 1);
                          m_menu.setLabel(option, settingsLabel(option));
                          m_overlay->refresh(m_menu);
                          break;
    case OptKeyFire:
    case OptKeyNuke:
    case OptKeyPrev:
    case OptKeyNext: {
        const Action a = option == OptKeyFire ? Action::Fire : option == OptKeyNuke ? Action::Nuke
                       : option == OptKeyPrev ? Action::PrevShip : Action::SwitchShip;
        m_waitingKey = a;
        m_menu.setLabel(option, settingsLabel(option));
        m_overlay->refresh(m_menu);
        break;
    }
    case OptResetKeys: {
        m_input.resetBindings();
        QSettings settings;
        settings.remove("keys");
        const int selected = m_menu.selectedIndex();
        showSettings();
        m_menu.select(selected);
        m_overlay->refresh(m_menu);
        break;
    }
    case OptBack: {
        const int from = m_screen == Screen::Records ? OptRecords
                       : m_screen == Screen::Settings ? OptSettings : OptInstructions;
        showMenu();
        m_menu.selectId(from);
        m_overlay->refresh(m_menu);
        break;
    }
    }
}

void Game::showMenu()
{
    m_screen = Screen::Menu;
    m_world.clear();
    m_player = nullptr;
    m_boss = nullptr;
    m_shake = 0;
    m_flash = 0;
    m_flashItem->setOpacity(0);
    m_escapeItem->setOpacity(0);
    m_shieldItem->setVisible(false);
    setSceneRect(m_scene.sceneRect());
    fitInView(sceneRect(), Qt::KeepAspectRatio);
    m_hud->setVisible(false);
    Sound::playMusic(Music::Main);
    std::vector<MenuModel::Option> options{{OptPlay, "Play"}, {OptTutorial, "Tutorial"}, {OptMode, modeLabel()},
                                           {OptInstructions, "Instructions"}, {OptRecords, "Records"},
                                           {OptSettings, "Settings"}};
#ifndef Q_OS_WASM
    options.push_back({OptExit, "Exit"});   // a web page can't close itself
#endif
    m_menu = MenuModel(std::move(options));
    m_overlay->show("THERANGE", QColor(255, 200, 90),
                    {}, m_menu, true);
}

void Game::showInstructions()
{
    m_screen = Screen::Instructions;
    // Built from the real bindings: the 2019 text had Fire and Switch swapped.
    auto first = [this](Action a) { return m_input.keysFor(a).section(" / ", 0, 0); };
    auto line = [this](const char *what, Action a) {
        return QString("%1%2").arg(QString(what), -20).arg(m_input.keysFor(a));
    };
    const QString body =
        QString("Each character destroys one kind of enemy,\n"
                "the one wearing its colour. Wrong shots bounce off.\n"
                "After enough kills the boss comes: only the NUKE hurts it.\n"
                "Charge nukes by killing its minions with the right character.\n\n")
        + QStringList{QString("Move").leftJustified(20) + first(Action::Up) + " " + first(Action::Left) + " "
                          + first(Action::Down) + " " + first(Action::Right) + " / arrow keys",
                      line("Fire", Action::Fire), QString("Switch character").leftJustified(20) + m_input.keysFor(Action::SwitchShip) + " next,  "
                          + m_input.keysFor(Action::PrevShip) + " back",
                      QString("Pick character").leftJustified(20) + "1 Speeder  2 Bomber  3 Destroyer",
                      line("Nuke (boss)", Action::Nuke), line("Pause", Action::Pause), line("Sound on / off", Action::Mute)}
              .join("\n");
    m_menu = MenuModel({{OptBack, "Back"}});
    m_overlay->show("HOW TO PLAY", QColor(120, 220, 255), body, m_menu);
}

void Game::showRecords()
{
    m_screen = Screen::Records;
    QSettings settings;
    Records records(settings);
    QStringList lines;
    lines << "High scores";
    for (int i = 0; i < kDifficultyCount; ++i)
        lines << QString("  %1%2").arg(QString(settingsFor(Difficulty(i)).name), -10).arg(records.best(Difficulty(i)), 7);
    lines << "";
    if (records.hasLast()) {
        const RunResult r = records.last();
        lines << QString("Last game  (%1, %2)").arg(settingsFor(r.mode).name, r.won ? "victory" : "defeat")
              << QString("Score %1    Kills %2    Time %3").arg(r.points).arg(r.kills).arg(formatTime(r.time))
              << QString("Ricochets %1    Escaped %2    Best combo %3").arg(r.ricochets).arg(r.escaped).arg(r.bestCombo);
    } else {
        lines << "No game played yet.";
    }
    m_menu = MenuModel({{OptBack, "Back"}});
    m_overlay->show("RECORDS", QColor(255, 200, 90), lines.join("\n"), m_menu);
}

// ---- Settings ---------------------------------------------------------------

void Game::loadBindings()
{
    QSettings settings;
    for (Action a : Input::rebindableActions()) {
        const int key = settings.value("keys/" + Input::settingsKey(a), 0).toInt();
        if (key != 0)
            m_input.rebind(a, key);
    }
}

QString Game::settingsLabel(int option) const
{
    auto volume = [](const char *what, int v) {
        return QString("%1:   <  %2 / 10  >").arg(what).arg(v);
    };
    auto key = [this](const char *what, Action a, int opt) {
        const bool waiting = m_waitingKey && *m_waitingKey == a && m_menu.selectedId() == opt;
        return QString("%1:   %2").arg(what, waiting ? QString("press a key...") : m_input.keysFor(a));
    };
    switch (option) {
    case OptMusicVolume:   return volume("Music", Sound::musicVolume());
    case OptEffectsVolume: return volume("Effects", Sound::effectsVolume());
    case OptKeyFire:       return key("Fire", Action::Fire, option);
    case OptKeyNuke:       return key("Nuke", Action::Nuke, option);
    case OptKeyPrev:       return key("Previous character", Action::PrevShip, option);
    case OptKeyNext:       return key("Next character", Action::SwitchShip, option);
    default:               return {};
    }
}

void Game::showSettings()
{
    m_screen = Screen::Settings;
    m_waitingKey.reset();
    std::vector<MenuModel::Option> options;
    for (int id : {OptMusicVolume, OptEffectsVolume, OptKeyFire, OptKeyNuke, OptKeyPrev, OptKeyNext})
        options.push_back({id, settingsLabel(id)});
    options.push_back({OptResetKeys, "Reset controls"});
    options.push_back({OptBack, "Back"});
    m_menu = MenuModel(std::move(options));
    const QString help = Sound::available()
        ? "A / D changes the volume. Enter on a control, then press the new key.\n"
          "Moving, 1 / 2 / 3 and the menus keep their keys."
        : "Enter on a control, then press the new key.\n"
          "Moving, 1 / 2 / 3 and the menus keep their keys. (No sound in this build.)";
    m_overlay->show("SETTINGS", QColor(120, 220, 255), help, m_menu);
}

void Game::captureKey(int key)
{
    const Action a = *m_waitingKey;
    m_waitingKey.reset();
    if (key != Qt::Key_Escape) {
        if (m_input.rebind(a, key)) {
            QSettings settings;
            for (Action b : Input::rebindableActions())   // a swap may have moved another one
                settings.setValue("keys/" + Input::settingsKey(b), m_input.primaryKey(b));
            Sound::play(Sfx::MenuSelect);
        } else {
            Sound::play(Sfx::Ricochet);   // a fixed key: refused
        }
    }
    m_input.clear();
    const int selected = m_menu.selectedIndex();
    showSettings();
    m_menu.select(selected);
    m_overlay->refresh(m_menu);
}

void Game::pause()
{
    m_screen = Screen::Paused;
    m_menu = MenuModel({{OptResume, "Resume"}, {OptRestart, "Restart"}, {OptMainMenu, "Main menu"}});
    m_overlay->show("PAUSED", Qt::white, {}, m_menu);
}

void Game::resume()
{
    m_overlay->hide();
    m_input.clear();
    m_clock.restart();   // no jump for the time spent paused
    m_screen = Screen::Playing;
}

void Game::showEnd()
{
    m_screen = Screen::Ended;
    m_endedAt = m_time;
    const bool won = m_fight->stage() == BossFight::Stage::Won;
    RunResult run;
    run.mode = m_difficulty;
    run.won = won || m_endless;   // endless comes after beating the boss
    run.points = m_score.points;
    run.kills = m_score.kills;
    run.ricochets = m_score.ricochets;
    run.escaped = m_score.escaped;
    run.time = m_runTime;
    run.bestCombo = m_score.combo.best();
    QSettings settings;
    Records records(settings);
    const int previous = records.best(m_difficulty);
    const bool record = !m_skipToBoss && !m_bot && records.submit(run);   // test runs are not records

    m_hud->banner({});
    QStringList lines;
    lines << QString("Score  %1").arg(run.points);
    lines << (record ? QString("NEW HIGH SCORE!  (was %1)").arg(previous)
                     : QString("High score (%1)  %2").arg(settingsFor(m_difficulty).name).arg(records.best(m_difficulty)));
    lines << "";
    lines << QString("Kills %1    Ricochets %2    Escaped %3").arg(run.kills).arg(run.ricochets).arg(run.escaped);
    lines << QString("Best combo %1    Time %2").arg(run.bestCombo).arg(formatTime(run.time));
    if (m_endless)
        lines << QString("Lasted %1 in endless").arg(formatTime(m_endlessTime));
    else if (won)
        lines << (m_level < kLevelCount ? QString("Level %1 of %2 cleared").arg(m_level).arg(kLevelCount)
                                        : QString("Every level cleared!"));
    std::vector<MenuModel::Option> options;
    if (won && m_level < kLevelCount)
        options.push_back({OptNextLevel, QString("Next level: %1").arg(levelInfo(m_level + 1).name)});
    if (won)
        options.push_back({OptEndless, "Keep going: endless"});
    options.push_back({OptRestart, "Play again"});
    options.push_back({OptMainMenu, "Main menu"});
    m_menu = MenuModel(std::move(options));
    const QString title = m_endless ? "ENDLESS OVER" : won ? "VICTORY" : "GAME OVER";
    m_overlay->show(title, won || m_endless ? QColor(255, 220, 90) : QColor(255, 80, 100), lines.join("\n"), m_menu);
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
    m_world.add(std::make_unique<Projectile>(m_player->ship(), m_player->muzzle()), 9);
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
    for (auto s : m_spawner->update(dt)) {
        if (m_tutorial.active()) {
            // One kind at a time, and only a couple on screen.
            s.kind = m_tutorial.kind();
            int alive = 0;
            for (Enemy *e : m_world.all<Enemy>())
                alive += e->kind() == s.kind;
            if (alive >= 2)
                continue;
        }
        const double half = Balance::enemy(s.kind).size.height() / 2;
        m_world.add(std::make_unique<Enemy>(s.kind, QPointF(s.x, -half), makePattern(s.kind, s.random01, speed)), 8);
    }
}

void Game::spawnBoss()
{
    const DifficultySettings mode = settingsFor(m_difficulty);
    QRandomGenerator rng(quint32(m_score.points) * 2654435761u + quint32(m_runTime * 1000));
    const double x = 400 + rng.bounded(1120);
    const LevelInfo level = levelInfo(m_level);
    m_boss = m_world.add(std::make_unique<Boss>(mode.bossNukes, levelMode(), rng.generate(), x, level.bossVariant,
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
    for (const auto &s : m_boss->takeSummons())
        m_world.add(std::make_unique<Enemy>(s.kind, s.at, makePattern(s.kind, s.random01, speed)), 8);
    for (const auto &s : m_boss->takeShots())
        m_world.add(std::make_unique<EnemyShot>(s.from, s.velocity), 11);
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
    for (Enemy *e : m_world.all<Enemy>())
        s.enemies.push_back({e->center(), e->velocity(), e->kind(), e->size().width() * 0.35, quintptr(e)});
    for (EnemyShot *o : m_world.all<EnemyShot>())
        s.orbs.push_back({o->center(), o->velocity(), EnemyKind::Boss, o->size().width() * 0.35});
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

void Game::react(const CombatEvents &ev)
{
    if (ev.bigKills > 0)
        Sound::play(Sfx::BigExplode);
    else if (ev.kills > 0)
        Sound::play(Sfx::Explode);
    if (ev.hits > 0)
        Sound::play(Sfx::Hit);
    if (ev.ricochets > 0)
        Sound::play(Sfx::Ricochet);
    if (ev.playerHit)
        Sound::play(Sfx::Hurt);
    if (ev.nukeHits > 0 && !ev.bossKilled)
        Sound::play(Sfx::NukeImpact);
    if (ev.bossKilled)
        Sound::play(Sfx::BossDeath);
    const int mult = m_score.combo.multiplier();
    if (mult > m_lastMultiplier)
        Sound::play(Sfx::Combo);
    m_lastMultiplier = mult;
    if (m_boss && ev.escaped > 0 && settingsFor(m_difficulty).escapeCostsHealth)
        m_boss->push(Balance::kBossEscapePush * ev.escaped);
    const bool shieldBroke = m_player->takeShieldBreak();
    if (shieldBroke) {
        m_combat->ring(m_world, m_player->center(), PowerUps::color(PowerKind::Shield), 140, 2.6, 0.35);
        m_world.add(std::make_unique<FloatingText>(m_player->center() - QPointF(0, 90), QString("BLOCKED"),
                                                   PowerUps::color(PowerKind::Shield), 40), 13);
        Sound::play(Sfx::Ricochet);
    }
    // An enemy got through: make it impossible to miss.
    for (const QPointF &at : ev.escapedAt) {
        const QPointF where(qBound(80.0, at.x(), Balance::kSceneWidth - 80), Balance::kSceneHeight - 60);
        m_world.add(std::make_unique<FloatingText>(where, m_boss ? QString("BOSS CLOSER") : QString("-1"),
                                                   QColor(255, 70, 80), 44), 13);
    }
    if (ev.escaped > 0) {
        m_escapeFlash = 0.45;
        m_shake = qMax(m_shake, 9.0);
        Sound::play(Sfx::Hurt);
    }
    for (const auto &p : ev.popups)
        m_world.add(std::make_unique<FloatingText>(p.at, p.text, p.color), 13);
    if (m_tutorial.active()) {
        for (int i = 0; i < ev.kills; ++i)
            m_tutorial.kill();
        m_killsOffset += ev.kills;
    }
    // Wrong character: say which one would have worked, right where it happened.
    if (!ev.wrongShots.empty()) {
        const auto &w = ev.wrongShots.front();
        m_hintShip = w.needed;
        m_hintTime = Balance::kWrongHintTime;
        if (m_wrongPopupCooldown <= 0) {
            m_wrongPopupCooldown = 0.7;
            m_world.add(std::make_unique<FloatingText>(w.at - QPointF(0, 40),
                                                       QString("%1 [%2]").arg(QString(shipName(w.needed)).toUpper())
                                                           .arg(int(w.needed) + 1),
                                                       shipColor(w.needed), 40), 13);
        }
    }
    if (ev.bigKills > 0)
        m_shake = qMax(m_shake, 5.0);
    if (ev.nukeHits > 0) {
        m_shake = qMax(m_shake, 22.0);
        m_flash = 0.3;
        m_hitStop = 0.09;
    }
    if (ev.playerHit) {
        m_shake = qMax(m_shake, 12.0);
        m_hitStop = qMax(m_hitStop, 0.06);
    }
    if (ev.bossKilled) {
        m_shake = 40;
        m_flash = 0.6;
        m_hitStop = 0.25;
        // The boss takes everything it brought with it.
        for (Enemy *e : m_world.all<Enemy>()) {
            m_combat->burst(m_world, e->center(), QColor(255, 220, 60), 16, 500, 18);
            e->kill();
        }
        for (EnemyShot *o : m_world.all<EnemyShot>())
            o->kill();
        endRun(true);
    }
}

void Game::dropPowerUp(const CombatEvents &ev)
{
    const int chain = m_score.combo.chain();
    if (PowerUps::dropsAt(m_lastChain, chain) && !ev.popups.empty()) {
        const bool fight = m_fight->stage() == BossFight::Stage::Fight;
        const PowerKind k = PowerUps::pick(m_powerRng, fight, m_player->health(), m_player->maxHealth());
        QPointF at = ev.popups.back().at;
        at.setY(qMin(at.y(), Balance::kPlayerAreaTop - 100.0));
        m_world.add(std::make_unique<PowerUp>(k, at), 12);
        m_combat->ring(m_world, at, PowerUps::color(k), 90, 2.5, 0.35);
    }
    m_lastChain = chain;
}

void Game::collectPowerUps()
{
    for (PowerUp *u : m_world.all<PowerUp>()) {
        if (!u->hitbox().intersects(m_player->hitbox()))
            continue;
        const PowerKind k = u->kind();
        switch (k) {
        case PowerKind::Shield: m_player->giveShield(PowerUps::kShieldTime); break;
        case PowerKind::Rapid:  m_player->giveRapid(PowerUps::kRapidTime); break;
        case PowerKind::Heal:   m_player->heal(); break;
        case PowerKind::Nuke:   m_fight->grantNuke(); break;
        }
        u->kill();
        m_combat->ring(m_world, m_player->center(), PowerUps::color(k), 120, 2.4, 0.3);
        m_world.add(std::make_unique<FloatingText>(m_player->center() - QPointF(0, 110),
                                                   QString(PowerUps::name(k)), PowerUps::color(k), 44), 13);
        Sound::play(Sfx::Combo);
    }
}

void Game::explodePlayer()
{
    const QPointF at = m_player->center();
    const QColor c = shipColor(m_player->ship());
    m_combat->burst(m_world, at, c, 36, 720, 26);
    m_combat->burst(m_world, at, Qt::white, 14, 420, 18);
    m_combat->ring(m_world, at, c, 160, 3.5, 0.5);
    m_combat->ring(m_world, at, Qt::white, 90, 2.4, 0.3);
    m_player->setOpacity(0);
    m_player->syncSprite();
    m_shake = 28;
    m_flash = 0.35;
    Sound::play(Sfx::BigExplode);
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

void Game::updateOverlay(double dt)
{
    // Boss bar, nuke meter and banners.
    const auto stage = m_fight->stage();
    if (m_boss)
        m_hud->updateBoss(m_boss->hp(), m_boss->maxHp(), m_boss->descent01());
    else
        m_hud->updateBoss(0, 0, 0);
    m_hud->updateNuke(stage == BossFight::Stage::Fight, m_fight->nukes(), m_fight->charge(),
                      m_input.keysFor(Action::Nuke));

    if (stage == BossFight::Stage::Warning) {
        const bool on = qFloor(m_time * 4) % 2 == 0;
        m_hud->banner(on ? "BOSS INCOMING" : "", "get ready", QColor(255, 80, 100));
    } else if (stage == BossFight::Stage::Fight && m_boss && m_boss->entering()) {
        m_hud->banner({}, QString("kill minions with the right character to charge the NUKE (%1)")
                              .arg(m_input.keysFor(Action::Nuke).toUpper()));
    } else if (stage == BossFight::Stage::Won) {
        m_hud->banner("VICTORY", QString("score %1").arg(m_score.points), QColor(255, 220, 90));
    } else if (stage == BossFight::Stage::Lost) {
        const bool line = m_player->health() > 0;
        m_hud->banner("GAME OVER", line ? "the boss reached the line" : QString("score %1").arg(m_score.points),
                      QColor(255, 80, 100));
    } else if (stage == BossFight::Stage::Waves && m_level > 1 && m_levelTime < Balance::kLevelBannerTime) {
        m_hud->banner(QString("LEVEL %1").arg(m_level), levelInfo(m_level).name, QColor(140, 220, 255));
    } else if (stage == BossFight::Stage::Endless && m_endlessTime < 2.5) {
        m_hud->banner("ENDLESS", "health restored - how long can you last?", QColor(255, 220, 90));
    } else {
        m_hud->banner({});
    }

    if (m_tutorial.showing() && stage == BossFight::Stage::Waves)
        m_hud->tip(m_tutorial.title(),
                   m_tutorial.subtitle(m_input.keysFor(Action::Fire),
                                       m_input.keysFor(Action::PrevShip) + " / " + m_input.keysFor(Action::SwitchShip)),
                   m_tutorial.active() ? shipColor(counterOf(m_tutorial.kind())).lighter(115) : QColor(255, 220, 90));
    else
        m_hud->tip({});
    // Shield bubble around the player (blinks when about to run out), and the
    // power-ups that are running, in the HUD.
    const double shield = m_player ? m_player->shieldLeft() : 0;
    m_shieldItem->setVisible(shield > 0 && (shield > 2 || qFloor(shield * 8) % 2 == 0));
    if (shield > 0) {
        const double r = qMax(m_player->size().width(), m_player->size().height()) * 0.55;
        m_shieldItem->setRect(QRectF(m_player->center() - QPointF(r, r), QSizeF(2 * r, 2 * r)));
    }
    QStringList powers;
    if (shield > 0)
        powers << QString("SHIELD %1s").arg(qCeil(shield));
    if (m_player && m_player->rapidLeft() > 0)
        powers << QString("RAPID %1s").arg(qCeil(m_player->rapidLeft()));
    m_hud->powers(powers.join("   "));
    m_wrongPopupCooldown = qMax(0.0, m_wrongPopupCooldown - dt);
    m_hintTime = qMax(0.0, m_hintTime - dt);
    if (m_hintTime > 0 && m_player && m_player->ship() != m_hintShip)
        m_hud->hint(QString("Wrong character! Use the %1: press %2")
                        .arg(QString(shipName(m_hintShip)).toUpper()).arg(int(m_hintShip) + 1),
                    shipColor(m_hintShip).lighter(120));
    else
        m_hud->hint({});

    // Flash and screen shake.
    m_flash = qMax(0.0, m_flash - dt);
    m_flashItem->setOpacity(qMin(0.55, m_flash * 1.8));
    m_escapeFlash = qMax(0.0, m_escapeFlash - dt);
    m_escapeItem->setOpacity(m_escapeFlash / 0.45);
    m_shake *= qExp(-7.0 * dt);
    if (m_shake < 0.5)
        m_shake = 0;
    auto *rng = QRandomGenerator::global();
    const QPointF offset = m_shake > 0 ? QPointF((rng->generateDouble() * 2 - 1) * m_shake,
                                                 (rng->generateDouble() * 2 - 1) * m_shake)
                                       : QPointF();
    setSceneRect(m_scene.sceneRect().translated(offset));
    fitInView(sceneRect(), Qt::KeepAspectRatio);
}

void Game::spawnStepDust()
{
    if (!m_player->steppedThisFrame())
        return;
    auto *rng = QRandomGenerator::global();
    const QPointF back = -m_player->velocity() * 0.08;   // dust trails behind
    for (int i = 0; i < Balance::kDustPerStep; ++i) {
        const QPointF jitter(rng->bounded(-12, 13), rng->bounded(-4, 5));
        const QPointF drift(back.x() + rng->bounded(-25, 26), -rng->bounded(10, 35));
        m_world.add(std::make_unique<Dust>(m_player->feet() + jitter, drift), 5);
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

void Game::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat())
        return;
    if (m_waitingKey) {
        captureKey(event->key());
        return;
    }
    if (event->key() == Qt::Key_F3)
        m_debug->setVisible(!m_debug->isVisible());
    m_input.keyDown(event->key());
}

void Game::keyReleaseEvent(QKeyEvent *event)
{
    if (!event->isAutoRepeat())
        m_input.keyUp(event->key());
}

void Game::mouseMoveEvent(QMouseEvent *event)
{
    const int i = m_overlay->optionAt(mapToScene(event->position().toPoint()));
    if (i >= 0 && i != m_menu.selectedIndex()) {
        m_menu.select(i);
        m_overlay->refresh(m_menu);
    }
}

void Game::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    const int i = m_overlay->optionAt(mapToScene(event->position().toPoint()));
    if (i >= 0) {
        m_menu.select(i);
        activate(m_menu.selectedId());
    }
}

void Game::focusOutEvent(QFocusEvent *event)
{
    m_input.clear();   // otherwise a key released elsewhere stays "held"
    if (m_screen == Screen::Playing)
        pause();       // don't keep playing while you are in another window
    QGraphicsView::focusOutEvent(event);
}

void Game::drawBackground(QPainter *painter, const QRectF &rect)
{
    painter->fillRect(rect, Qt::black);   // letterbox bars outside the scene
    const QRectF scene = m_scene.sceneRect();
    // Cover the scene, cropping the image's extra height evenly.
    const double scale = qMax(scene.width() / m_background.width(),
                              scene.height() / m_background.height());
    const QSizeF src(scene.width() / scale, scene.height() / scale);
    const QRectF source(QPointF((m_background.width() - src.width()) / 2,
                                (m_background.height() - src.height()) / 2), src);
    painter->drawPixmap(scene, m_background, source);
}

void Game::drawForeground(QPainter *painter, const QRectF &rect)
{
    // Letterbox bars on top of everything: enemies entering from above or
    // leaving below must not show outside the play area.
    QPainterPath outside;
    outside.addRect(rect);
    QPainterPath inside;
    inside.addRect(m_scene.sceneRect());
    painter->fillPath(outside.subtracted(inside), Qt::black);
}

void Game::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    fitInView(sceneRect(), Qt::KeepAspectRatio);
}
