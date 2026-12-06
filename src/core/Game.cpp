#include "core/Game.h"
#include <QApplication>
#include <QFont>
#include <QGraphicsRectItem>
#include <QGraphicsSimpleTextItem>
#include <QtMath>
#include <QKeyEvent>
#include <QPainterPath>
#include "art/Art.h"
#include "core/Balance.h"
#include "core/Frame.h"
#include "entities/Boss.h"
#include "entities/Enemy.h"
#include "entities/EnemyShot.h"
#include "entities/Nuke.h"
#include "fx/Particle.h"
#include "entities/Player.h"
#include "entities/Projectile.h"
#include "fx/Dust.h"
#include "ui/Hud.h"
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

    m_flashItem = m_scene.addRect(m_scene.sceneRect(), QPen(Qt::NoPen), Qt::white);
    m_flashItem->setZValue(950);
    m_flashItem->setOpacity(0);
    m_difficulty = difficultyFromKey(QSettings().value("difficulty").toString());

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
    m_world.clear();
    const DifficultySettings mode = settingsFor(m_difficulty);
    m_player = m_world.add(std::make_unique<Player>(Balance::playerArea(), mode.playerHealth, mode.invulnTime), 10);
    const quint32 seed = QRandomGenerator::global()->generate();
    m_spawner = std::make_unique<Spawner>(seed, mode);
    m_combat = std::make_unique<Combat>(seed ^ 0x9e3779b9u, mode);
    m_score = {};
    DifficultySettings fightMode = mode;
    if (m_skipToBoss)
        fightMode.bossAfterKills = 0;
    m_fight = std::make_unique<BossFight>(fightMode);
    m_boss = nullptr;
    m_lastKills = 0;
    m_endTimer = 0;
    m_shake = 0;
    m_flash = 0;
    m_hud->reset(mode.playerHealth, mode.name);
    m_hud->banner({});
    m_input.clear();
    m_clock.start();
    m_timer.start();
}

void Game::tick()
{
    const double dt = qMin(m_clock.restart() / 1000.0, Balance::kMaxFrameDt);

    if (m_input.pressed(Action::Quit)) {
        close();
        return;
    }

    for (auto [action, mode] : {std::pair{Action::ModeEasy, Difficulty::Easy},
                                std::pair{Action::ModeNormal, Difficulty::Normal},
                                std::pair{Action::ModeHard, Difficulty::Hard}}) {
        if (m_input.pressed(action)) {
            setDifficulty(mode);
            return;
        }
    }

    m_time += dt;
    const auto stage = m_fight->stage();
    if (stage == BossFight::Stage::Won || stage == BossFight::Stage::Lost) {
        m_endTimer -= dt;
        if (m_endTimer <= 0) {
            start();   // end screens come in stage 4; for now restart the run
            return;
        }
    }

    // Game over freezes the action; victory lets the explosion play out.
    if (stage != BossFight::Stage::Lost) {
        m_world.update(dt, Frame{m_input, m_player->center()});
        fire();
        fireNuke();
        if (m_fight->update(dt, m_score.kills))
            spawnBoss();
        if (m_fight->spawnsWaves())
            spawnEnemies(dt);
        runBoss();
        const CombatEvents ev = m_combat->resolve(m_world, *m_player, m_score);
        m_fight->addKills(m_score.kills - m_lastKills);
        m_lastKills = m_score.kills;
        react(ev);
        spawnStepDust();
        if (m_boss && m_boss->isDead())
            m_boss = nullptr;   // the World deletes it in sweep()
        m_world.sweep();
    }

    const auto now = m_fight->stage();
    if (now != BossFight::Stage::Won && now != BossFight::Stage::Lost && m_player->health() <= 0)
        endRun(false);

    m_hud->update(*m_player, m_score);
    updateOverlay(dt);
    updateDebugText(dt);
    m_input.endFrame();
}

void Game::setDifficulty(Difficulty d)
{
    m_difficulty = d;
    QSettings().setValue("difficulty", difficultyKey(d));
    start();
}

void Game::fire()
{
    if (m_player->firedThisFrame())
        m_world.add(std::make_unique<Projectile>(m_player->ship(), m_player->muzzle()), 9);
}

void Game::spawnEnemies(double dt)
{
    for (const auto &s : m_spawner->update(dt)) {
        const double half = Balance::enemy(s.kind).size.height() / 2;
        m_world.add(std::make_unique<Enemy>(s.kind, QPointF(s.x, -half),
                                            makePattern(s.kind, s.random01, settingsFor(m_difficulty).enemySpeed)),
                    8);
    }
}

void Game::spawnBoss()
{
    const DifficultySettings mode = settingsFor(m_difficulty);
    const double x = 400 + QRandomGenerator::global()->bounded(1120);
    m_boss = m_world.add(std::make_unique<Boss>(mode.bossNukes, mode, QRandomGenerator::global()->generate(), x), 7);
    m_shake = 10;
}

void Game::runBoss()
{
    if (!m_boss || m_boss->isDead())
        return;
    const double speed = settingsFor(m_difficulty).enemySpeed;
    for (const auto &s : m_boss->takeSummons())
        m_world.add(std::make_unique<Enemy>(s.kind, s.at, makePattern(s.kind, s.random01, speed)), 8);
    for (const auto &s : m_boss->takeShots())
        m_world.add(std::make_unique<EnemyShot>(s.from, s.velocity), 11);
    if (m_boss->startedWindupThisFrame()) {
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

void Game::fireNuke()
{
    if (m_input.pressed(Action::Nuke) && m_fight->useNuke()) {
        m_world.add(std::make_unique<Nuke>(m_player->muzzle()), 9);
        m_shake = qMax(m_shake, 6.0);
    }
}

void Game::react(const CombatEvents &ev)
{
    if (ev.nukeHits > 0) {
        m_shake = qMax(m_shake, 22.0);
        m_flash = 0.3;
    }
    if (ev.playerHit)
        m_shake = qMax(m_shake, 12.0);
    if (ev.bossKilled) {
        m_shake = 40;
        m_flash = 0.6;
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

void Game::endRun(bool won)
{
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
    m_hud->updateNuke(stage == BossFight::Stage::Fight, m_fight->nukes(), m_fight->charge());

    if (stage == BossFight::Stage::Warning) {
        const bool on = qFloor(m_time * 4) % 2 == 0;
        m_hud->banner(on ? "BOSS INCOMING" : "", "get ready", QColor(255, 80, 100));
    } else if (stage == BossFight::Stage::Fight && m_boss && m_boss->entering()) {
        m_hud->banner({}, "kill minions with the right character to charge the NUKE (SPACE)");
    } else if (stage == BossFight::Stage::Won) {
        m_hud->banner("VICTORY", QString("score %1").arg(m_score.points), QColor(255, 220, 90));
    } else if (stage == BossFight::Stage::Lost) {
        const bool line = m_player->health() > 0;
        m_hud->banner("GAME OVER", line ? "the boss reached the line" : QString("score %1").arg(m_score.points),
                      QColor(255, 80, 100));
    } else {
        m_hud->banner({});
    }

    // Flash and screen shake.
    m_flash = qMax(0.0, m_flash - dt);
    m_flashItem->setOpacity(qMin(0.55, m_flash * 1.8));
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
                             .arg(m_spawner->interval(), 0, 'f', 2)
                             .arg(m_score.kills).arg(m_score.ricochets).arg(m_score.escaped));
}

void Game::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat())
        return;
    if (event->key() == Qt::Key_F3)
        m_debug->setVisible(!m_debug->isVisible());
    m_input.keyDown(event->key());
}

void Game::keyReleaseEvent(QKeyEvent *event)
{
    if (!event->isAutoRepeat())
        m_input.keyUp(event->key());
}

void Game::focusOutEvent(QFocusEvent *event)
{
    m_input.clear();   // otherwise a key released elsewhere stays "held"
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
