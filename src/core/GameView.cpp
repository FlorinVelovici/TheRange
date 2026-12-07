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

// Game: the window side: keyboard, mouse, focus, drawing and resizing.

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
