#pragma once
#include <QColor>
#include <QList>
#include <QPixmap>
#include <QPointF>
#include <QRectF>
#include <QString>

class QGraphicsScene;
class QGraphicsItem;
class QGraphicsRectItem;
class QGraphicsSimpleTextItem;

// One box of an inventory screen: an icon, its name, a small label (ON,
// a price in stars, 2/2) and two lines shown below the grid while selected.
struct InventoryTile
{
    QPixmap icon;
    QString name;
    QString badge;
    QColor badgeColor = Qt::white;
    bool locked = false;   // grey icon and a padlock: not earned / not open
    bool owned = false;    // a gold frame: earned, or turned on
    QString detail;        // shown under the grid when selected
    QString detail2;
};

// The cursor in a grid of `count` boxes, `columns` wide: arrows move it and
// it stops at the edges (the last row may be shorter).
int inventoryMove(int index, int count, int columns, int dx, int dy);

// Achievements, the workshop's perks and the upgrade to choose, drawn as a
// grid of boxes in the scene like a game inventory.
class InventoryView
{
public:
    explicit InventoryView(QGraphicsScene *scene);
    ~InventoryView();

    void show(const QString &title, const QColor &titleColor, const QString &subtitle,
              const QList<InventoryTile> &tiles, int columns, int selected, bool backButton);
    void refresh(int selected);   // the cursor moved
    void hide();
    bool isVisible() const { return m_visible; }

    int tileAt(QPointF scenePos) const;   // -1 if none
    bool backAt(QPointF scenePos) const;
    QList<QRectF> tileRects() const { return m_rects; }
    QString tileName(int i) const { return i >= 0 && i < m_tiles.size() ? m_tiles[i].name : QString(); }

private:
    QGraphicsSimpleTextItem *addText(const QString &text, int px, bool bold, const QColor &color);

    QGraphicsScene *m_scene;
    bool m_visible = false;
    QList<QGraphicsItem *> m_items;
    QList<InventoryTile> m_tiles;
    QList<QRectF> m_rects;
    QGraphicsRectItem *m_cursor = nullptr;
    QGraphicsSimpleTextItem *m_detail = nullptr;
    QGraphicsSimpleTextItem *m_detail2 = nullptr;
    QGraphicsRectItem *m_back = nullptr;
    double m_detailY = 0;
};
