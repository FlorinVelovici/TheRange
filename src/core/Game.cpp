#include "core/Game.h"
#include <QApplication>
#include <QFont>
#include <QGraphicsSimpleTextItem>
#include <QKeyEvent>
#include "art/Art.h"
#include "core/Balance.h"
#include "entities/Player.h"
#include "fx/Dust.h"
#include <QRandomGenerator>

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
    m_debug->setPos(20, 20);
    m_debug->setZValue(1000);
    m_debug->setVisible(false);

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
    m_player = m_world.add(std::make_unique<Player>(Balance::playerArea()), 10);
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

    m_world.update(dt, m_input);
    spawnStepDust();
    m_world.sweep();
    updateDebugText(dt);
    m_input.endFrame();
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
        m_debug->setText(QString("FPS %1\nShip %2").arg(m_fps).arg(shipName(m_player->ship())));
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

void Game::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    fitInView(m_scene.sceneRect(), Qt::KeepAspectRatio);
}
