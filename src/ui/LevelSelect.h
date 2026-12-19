#pragma once
#include <QColor>
#include <QList>
#include <QPointF>
#include <QRectF>
#include "core/Level.h"

class QGraphicsScene;
class QGraphicsItem;
class QGraphicsRectItem;
class QGraphicsSimpleTextItem;

// The grid of levels (5 per world) as pure logic: one row per world, a cursor that
// moves with the arrows and stops at the edges. Locked levels can be looked
// at but not played.
class LevelGridModel
{
public:
    LevelGridModel(int unlocked = 1, int selected = 1)
        : m_unlocked(qBound(1, unlocked, kLevelCount)), m_selected(qBound(1, selected, kLevelCount)) {}

    int selected() const { return m_selected; }
    int unlocked() const { return m_unlocked; }
    bool canPlay(int level) const { return level >= 1 && level <= m_unlocked; }
    static int column(int level) { return (level - 1) % kLevelsPerWorld; }
    static int row(int level) { return (level - 1) / kLevelsPerWorld; }
    static int levelAt(int column, int row) { return row * kLevelsPerWorld + column + 1; }

    void select(int level)
    {
        if (level >= 1 && level <= kLevelCount)
            m_selected = level;
    }
    void move(int dx, int dy)
    {
        const int c = qBound(0, column(m_selected) + dx, kLevelsPerWorld - 1);
        const int r = qBound(0, row(m_selected) + dy, kWorldCount - 1);
        m_selected = levelAt(c, r);
    }

private:
    int m_unlocked;
    int m_selected;
};

// Draws the grid in the scene: cells with the number, name, stars or a lock,
// the world names on the left and the details of the selected level below.
class LevelSelectView
{
public:
    struct CellInfo { int stars = 0; int best = 0; };

    explicit LevelSelectView(QGraphicsScene *scene);
    ~LevelSelectView();

    void show(const LevelGridModel &model, const QList<CellInfo> &cells, int totalStars);
    void setTouch(bool touch) { m_touch = touch; }
    void refresh(const LevelGridModel &model);   // the selection moved
    void hide();
    bool isVisible() const { return m_visible; }

    int levelAt(QPointF scenePos) const;   // 0 if none
    bool backAt(QPointF scenePos) const;

    static QRectF cellRect(int level);

private:
    QGraphicsSimpleTextItem *addText(const QString &text, int px, bool bold, const QColor &color);

    QGraphicsScene *m_scene;
    bool m_visible = false;
    QList<QGraphicsItem *> m_items;
    QList<CellInfo> m_cells;
    QGraphicsRectItem *m_cursor = nullptr;
    QGraphicsSimpleTextItem *m_detail = nullptr;
    QGraphicsSimpleTextItem *m_detail2 = nullptr;
    bool m_touch = false;   // hints for a tap instead of Enter / Esc
    QGraphicsRectItem *m_back = nullptr;
};
