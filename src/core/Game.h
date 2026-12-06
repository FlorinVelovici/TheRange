#pragma once
#include <QElapsedTimer>
#include <QGraphicsView>
#include <QTimer>
#include "core/Input.h"
#include "core/World.h"

class Player;
class QGraphicsSimpleTextItem;

// The window and the game loop: one timer drives everything at ~60 FPS,
// instead of one QTimer per object like the original.
class Game : public QGraphicsView
{
    Q_OBJECT
public:
    explicit Game(QWidget *parent = nullptr);
    ~Game() override;

    void start();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void drawBackground(QPainter *painter, const QRectF &rect) override;

private:
    void tick();
    void updateDebugText(double dt);
    void spawnStepDust();

    QGraphicsScene m_scene;
    QPixmap m_background;
    World m_world;
    Input m_input;
    QTimer m_timer;
    QElapsedTimer m_clock;
    Player *m_player = nullptr;

    QGraphicsSimpleTextItem *m_debug = nullptr;   // F3: FPS + current ship
    double m_fpsAccum = 0;
    int m_fpsFrames = 0;
    int m_fps = 0;
};
