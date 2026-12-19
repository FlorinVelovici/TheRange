#include "core/Game.h"
#ifdef Q_OS_WASM
#include <emscripten.h>
#include <emscripten/val.h>
#endif
#include <QApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cstdio>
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
#include <QTouchEvent>
#include <QStringList>
#include <QRandomGenerator>
#include <QSettings>

// Game: the window side: keyboard, mouse, focus, drawing and resizing.

void Game::keyPressEvent(QKeyEvent *event)
{
    if (event->isAutoRepeat())
        return;
    if (m_waitingKey) {
        captureKey(event->key());
        return;
    }
    m_padActive = false;   // hints name keys again
    if (event->key() == Qt::Key_F11) {
        toggleFullScreen();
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
    if (m_screen == Screen::Levels) {
        const int level = m_levelView->levelAt(mapToScene(event->position().toPoint()));
        if (level > 0 && level != m_grid.selected()) {
            m_grid.select(level);
            m_levelView->refresh(m_grid);
        }
        return;
    }
    if (isInventoryScreen()) {
        const int i = m_inventory->tileAt(mapToScene(event->position().toPoint()));
        if (i >= 0 && i != m_menu.selectedIndex()) {
            m_menu.select(i);
            m_inventory->refresh(i);
        }
        return;
    }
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
    const QPointF at = mapToScene(event->position().toPoint());
    if (m_screen == Screen::Levels) {
        if (m_levelView->backAt(at)) {
            activate(OptBack);
        } else if (const int level = m_levelView->levelAt(at)) {
            m_grid.select(level);
            m_levelView->refresh(m_grid);
            playLevel(level);
        }
        return;
    }
    if (isInventoryScreen()) {
        if (m_inventory->backAt(at))
            activate(OptBack);
        else if (const int i = m_inventory->tileAt(at); i >= 0)
            inventoryActivate(i);
        return;
    }
    const int i = m_overlay->optionAt(at);
    if (i >= 0) {
        m_menu.select(i);
        const int id = m_menu.selectedId();
        if (isStepOption(id))   // "<  value  >": the left half goes down, the right half up
            stepOption(id, at.x() < Balance::kSceneWidth / 2 ? -1 : 1);
        else
            activate(id);
    }
}

void Game::setTouchMode(bool on)
{
    m_touchMode = on;
    m_overlay->setLarge(on);
    if (!m_touchItem) {
        m_touchItem = new TouchOverlay(m_touch);
        m_scene.addItem(m_touchItem);
    }
    updateSideRoom();
    m_touchItem->setVisible(on && m_screen == Screen::Playing);
}

bool Game::viewportEvent(QEvent *event)
{
    switch (event->type()) {
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TouchCancel: {
        if (!m_touchMode)
            setTouchMode(true);
        // In menus the touch is left alone: Qt turns it into a mouse click.
        if (m_screen != Screen::Playing)
            return QGraphicsView::viewportEvent(event);
        if (m_webTouch)   // the page sends these fingers (readWebTouches); Qt still
            return QGraphicsView::viewportEvent(event);   // sees them, or a finger lifted here stays "down" for its menus
        auto *touch = static_cast<QTouchEvent *>(event);
        for (const QEventPoint &p : touch->points()) {
            const QPointF at = mapToScene(p.position().toPoint());
            switch (p.state()) {
            case QEventPoint::Pressed:  m_touch.begin(p.id(), at); break;
            case QEventPoint::Updated:  m_touch.move(p.id(), at); break;
            case QEventPoint::Released: m_touch.end(p.id()); break;
            default: break;
            }
        }
        if (event->type() == QEvent::TouchCancel)
            m_touch.clear();
        event->accept();
        return true;
    }
    default:
        return QGraphicsView::viewportEvent(event);
    }
}

// The fingers on screen become actions, so the game itself does not need to
// know about touch.
void Game::readWebTouches()
{
#ifdef Q_OS_WASM
    // The page queues [kind, id, x, y] per finger change: kind 0 down, 1 move,
    // 2 up; x and y in CSS pixels from the page's top-left corner (Qt's
    // global coordinates there).
    if (!m_webTouch)
        return;
    emscripten::val queue = emscripten::val::global("theRangeTouches");
    if (queue.isUndefined() || queue.isNull())
        return;
    const int n = queue["length"].as<int>();
    if (n == 0)
        return;
    if (!m_touchMode)
        setTouchMode(true);
    for (int i = 0; i + 3 < n; i += 4) {
        const int kind = queue[i].as<int>();
        const int id = queue[i + 1].as<int>();
        const QPointF global(queue[i + 2].as<double>(), queue[i + 3].as<double>());
        if (m_screen != Screen::Playing)
            continue;   // menus get the same touch from Qt, as a click
        const QPointF at = mapToScene(viewport()->mapFromGlobal(global).toPoint());
        switch (kind) {
        case 0: m_touch.begin(id, at); break;
        case 1: m_touch.move(id, at); break;
        default: m_touch.end(id); break;
        }
    }
    queue.set("length", 0);
#endif
}

void Game::runTestHooks()
{
#ifdef Q_OS_WASM
    if (!m_testHooks)
        return;
    using emscripten::val;
    val global = val::global("globalThis");
    const val command = global["theRangeCommand"];
    if (command.isString()) {
        const QString c = QString::fromStdString(command.as<std::string>());
        global.set("theRangeCommand", val::undefined());
        if (c == "upgrade" && m_screen == Screen::Playing)
            offerUpgrade();
        if (c.startsWith("stars:"))   // bonus stars, to open Workshop things
            QSettings().setValue("streak/stars", c.mid(6).toInt());
        if (c.startsWith("unlock:"))  // open levels up to this one
            QSettings().setValue("levels/unlocked", c.mid(7).toInt());
        if (c.startsWith("lose:") && m_screen == Screen::Playing && m_player) {
            m_score.points = c.mid(5).toInt();
            while (m_player->health() > 0)
                m_player->loseHealth();
        }
    }
    // Where things are, in CSS pixels from the page's top-left corner.
    auto at = [this](QPointF scenePoint) {
        const QPointF p = viewport()->mapToGlobal(mapFromScene(scenePoint));
        return QJsonArray{p.x(), p.y()};
    };
    QJsonObject state{{"screen", int(m_screen)}, {"touch", m_touchMode}, {"side", m_sideRoom}, {"skin", Art::skin()}};
    const QRectF field = m_scene.sceneRect();
    state["field"] = QJsonArray{at(field.topLeft()), at(field.bottomRight())};
    QJsonObject buttons;
    for (const auto &b : m_touch.buttons())
        buttons[QString::number(int(b.action))] = QJsonObject{{"at", at(b.center)}, {"r", b.radius * transform().m11()}};
    state["buttons"] = buttons;
    QJsonArray options;
    const QList<QRectF> rects = m_inventory->isVisible() ? m_inventory->tileRects()
                              : m_overlay->isVisible()   ? m_overlay->optionRects()
                                                         : QList<QRectF>();
    for (int i = 0; i < rects.size() && i < m_menu.count(); ++i)
        options.append(QJsonObject{{"label", m_menu.labelAt(i)}, {"at", at(rects[i].center())}});
    state["options"] = options;
    if (m_overlay->isVisible())
        state["body"] = m_overlay->body();
    if (m_player) {
        state["ship"] = int(m_player->ship());
        state["player"] = at(m_player->pos());
        state["health"] = m_player->health();
        state["level"] = m_level;
    }
    const QByteArray json = QJsonDocument(state).toJson(QJsonDocument::Compact);
    global.set("theRangeState", json.toStdString());
#endif
}

void Game::applyTouch()
{
    readWebTouches();
    if (!m_touchMode)
        return;
    if (m_screen != Screen::Playing)
        m_touch.clear();   // a pause or the end screen lets every finger go
    m_input.setDeviceActions(Input::Touch, m_touch.take());
    if (m_touchItem) {
        m_touchItem->setVisible(m_screen == Screen::Playing);
        if (m_player && m_fight)
            m_touchItem->setState(m_player->ship(), m_fight->nukes() > 0, m_touch.version());
    }
}

void Game::releaseTouch()
{
    m_touch.clear();
    applyTouch();
}

QString Game::pressText(ShipType ship) const
{
    static const char *const kColours[] = {"cyan", "magenta", "orange"};
    static const char *const kPad[] = {"X", "B", "Y"};
    if (m_padActive)
        return QString("press %1 on the controller").arg(kPad[int(ship)]);
    return m_touchMode ? QString("tap the %1 button").arg(kColours[int(ship)])
                       : QString("press %1").arg(int(ship) + 1);
}

void Game::paintEvent(QPaintEvent *event)
{
    QElapsedTimer t;
    if (m_profile)
        t.start();
    QGraphicsView::paintEvent(event);
    if (m_profile) {
        const double paintMs = t.nsecsElapsed() / 1e6;
        m_profPaint += paintMs;
        if (paintMs > 12.0) {
            const QRect area = event->region().boundingRect();
            std::fprintf(stderr, "slow paint %.1f ms, %dx%d\n", paintMs, area.width(), area.height());
        }
        ++m_profPaints;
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
    if (m_touchItem && m_touchItem->isVisible() && m_touch.inSide())
        m_touchItem->paintControls(painter);
}

QRectF Game::viewRect() const
{
    return m_scene.sceneRect().adjusted(-m_sideRoom, 0, m_sideRoom, 0);
}

void Game::updateSideRoom()
{
    double room = 0;
    const QSize size = viewport()->size();
    if (m_touchMode && size.height() > 0) {
        const QRectF field = m_scene.sceneRect();
        room = qMax(0.0, (double(size.width()) / size.height() * field.height() - field.width()) / 2);
        if (room < TouchControls::kMinSide)
            room = 0;   // too little: the buttons stay over the field
    }
    if (qFuzzyCompare(room + 1, m_sideRoom + 1))
        return;
    m_sideRoom = room;
    m_touch.setSideRoom(room);
    if (m_touchItem)
        m_touchItem->relayout();
    setSceneRect(viewRect());
    fitInView(sceneRect(), Qt::KeepAspectRatio);
    viewport()->update();
}

void Game::resizeEvent(QResizeEvent *event)
{
    QGraphicsView::resizeEvent(event);
    updateSideRoom();
    fitInView(sceneRect(), Qt::KeepAspectRatio);
    viewport()->update();   // repaint everything once: the view only repaints what changed
}
