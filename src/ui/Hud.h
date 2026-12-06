#pragma once
#include <QList>
#include <QString>
#include "core/Types.h"

class QGraphicsScene;
class QGraphicsSimpleTextItem;
class QGraphicsPixmapItem;
class QGraphicsRectItem;
class Player;
struct Score;

// Score, health and the current character, with the enemy it can destroy.
class Hud
{
public:
    explicit Hud(QGraphicsScene *scene);

    void reset(int maxHealth, const QString &modeName);   // at the start of a run

    void update(const Player &player, const Score &score);

private:
    QGraphicsScene *m_scene;
    QGraphicsSimpleTextItem *m_score;
    QGraphicsSimpleTextItem *m_mode;
    QList<QGraphicsRectItem *> m_pips;
    QGraphicsRectItem *m_card;
    QGraphicsSimpleTextItem *m_ship;
    QGraphicsSimpleTextItem *m_target;
    QGraphicsPixmapItem *m_targetIcon;
    int m_shownShip = -1;
};
