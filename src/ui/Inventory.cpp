#include "ui/Inventory.h"
#include <QFont>
#include <QGraphicsPathItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QPainterPath>
#include <QPen>
#include "core/Balance.h"
#include "ui/OutlinedText.h"

namespace {
constexpr int kZ = 1100;
constexpr double kTileW = 190, kTileH = 214, kGap = 22, kIcon = 120;
constexpr double kTop = 210;
const QColor kInk(20, 10, 30);
const QColor kAccent(255, 200, 90);
const QColor kGold(255, 214, 90);

QPainterPath padlock(QPointF c, double s)
{
    QPainterPath p;
    p.addRoundedRect(QRectF(c.x() - s * 0.5, c.y() - s * 0.1, s, s * 0.75), s * 0.12, s * 0.12);
    QPainterPath shackle;
    shackle.addEllipse(QRectF(c.x() - s * 0.32, c.y() - s * 0.55, s * 0.64, s * 0.8));
    QPainterPath hole;
    hole.addEllipse(QRectF(c.x() - s * 0.2, c.y() - s * 0.43, s * 0.4, s * 0.62));
    return p.united(shackle.subtracted(hole));
}
} // namespace

int inventoryMove(int index, int count, int columns, int dx, int dy)
{
    if (count <= 0 || columns <= 0)
        return 0;
    const int rows = (count + columns - 1) / columns;
    int column = index % columns + dx;
    int row = index / columns + dy;
    row = qBound(0, row, rows - 1);
    const int inRow = row == rows - 1 ? count - row * columns : columns;   // the last row may be shorter
    column = qBound(0, column, inRow - 1);
    return row * columns + column;
}

InventoryView::InventoryView(QGraphicsScene *scene) : m_scene(scene) {}

InventoryView::~InventoryView()
{
    hide();
}

QGraphicsSimpleTextItem *InventoryView::addText(const QString &text, int px, bool bold, const QColor &color)
{
    auto *t = new OutlinedText;
    t->setText(text);
    m_scene->addItem(t);
    QFont f("sans-serif");
    f.setPixelSize(px);
    f.setBold(bold);
    t->setFont(f);
    t->setBrush(color);
    t->setPen(QPen(kInk, px >= 80 ? 4 : 1.2));
    t->setZValue(kZ + 3);
    m_items << t;
    return t;
}

void InventoryView::show(const QString &title, const QColor &titleColor, const QString &subtitle,
                         const QList<InventoryTile> &tiles, int columns, int selected, bool backButton)
{
    hide();
    m_visible = true;
    m_tiles = tiles;
    const double W = Balance::kSceneWidth, H = Balance::kSceneHeight;
    auto *dim = m_scene->addRect(0, 0, W, H, QPen(Qt::NoPen), QColor(16, 8, 28, 215));
    dim->setZValue(kZ);
    m_items << dim;

    auto *t = addText(title, 84, true, titleColor);
    t->setPos(W / 2 - t->boundingRect().width() / 2, 40);
    auto *sub = addText(subtitle, 28, true, QColor(225, 215, 240));
    sub->setPos(W / 2 - sub->boundingRect().width() / 2, 142);

    const int count = int(tiles.size());
    const int rows = (count + columns - 1) / qMax(1, columns);
    // Few rows (the workshop, the upgrade choice): in the middle of the screen.
    const double top = qMax(kTop, (H - rows * (kTileH + kGap)) / 2 - 60);
    for (int i = 0; i < count; ++i) {
        const int row = i / columns;
        const int inRow = row == rows - 1 ? count - row * columns : columns;
        const double rowWidth = inRow * kTileW + (inRow - 1) * kGap;   // each row centred
        const QRectF r(W / 2 - rowWidth / 2 + (i % columns) * (kTileW + kGap), top + row * (kTileH + kGap),
                       kTileW, kTileH);
        m_rects << r;
        const InventoryTile &tile = tiles[i];

        auto *box = m_scene->addRect(r, QPen(tile.owned ? kGold : QColor(110, 96, 130), tile.owned ? 5 : 3),
                                     tile.owned ? QColor(70, 50, 40, 235) : QColor(36, 26, 50, 235));
        box->setZValue(kZ + 1);
        m_items << box;

        const QPixmap icon = tile.icon.scaled(int(kIcon), int(kIcon), Qt::KeepAspectRatio, Qt::FastTransformation);
        auto *pm = m_scene->addPixmap(icon);
        pm->setPos(r.center().x() - icon.width() / 2.0, r.top() + 16);
        pm->setZValue(kZ + 2);
        m_items << pm;
        if (tile.locked) {
            auto *lock = m_scene->addPath(padlock(QPointF(r.right() - 34, r.top() + 112), 34), QPen(kInk, 2),
                                          QColor(200, 190, 215));
            lock->setZValue(kZ + 3);
            m_items << lock;
        }

        auto *name = addText(tile.name, 22, true, tile.locked ? QColor(150, 140, 165) : QColor(240, 232, 250));
        if (name->boundingRect().width() > kTileW - 16)
            name->setScale((kTileW - 16) / name->boundingRect().width());
        name->setPos(r.center().x() - name->boundingRect().width() * name->scale() / 2, r.top() + 144);
        if (!tile.badge.isEmpty()) {
            auto *badge = addText(tile.badge, 20, true, tile.badgeColor);
            badge->setPos(r.center().x() - badge->boundingRect().width() / 2, r.top() + 176);
        }
    }
    m_detailY = top + rows * (kTileH + kGap) + 14;

    m_cursor = m_scene->addRect({}, QPen(kAccent, 6), Qt::NoBrush);
    m_cursor->setZValue(kZ + 4);
    m_items << m_cursor;
    m_detail = addText({}, 34, true, Qt::white);
    m_detail2 = addText({}, 26, false, QColor(220, 210, 235));

    if (backButton) {
        m_back = m_scene->addRect(120, 960, 240, 70, QPen(QColor(255, 255, 255, 80), 3), QColor(50, 30, 60, 220));
        m_back->setZValue(kZ + 1);
        m_items << m_back;
        auto *back = addText("Back", 36, true, QColor(225, 215, 235));
        back->setPos(240 - back->boundingRect().width() / 2, 995 - back->boundingRect().height() / 2);
    }
    refresh(selected);
}

void InventoryView::refresh(int selected)
{
    if (!m_visible || m_rects.isEmpty())
        return;
    selected = qBound(0, selected, int(m_rects.size()) - 1);
    m_cursor->setRect(m_rects[selected].adjusted(-7, -7, 7, 7));
    const InventoryTile &tile = m_tiles[selected];
    const double cx = Balance::kSceneWidth / 2;
    m_detail->setText(tile.detail);
    m_detail->setPos(cx - m_detail->boundingRect().width() / 2, m_detailY);
    m_detail2->setText(tile.detail2);
    m_detail2->setPos(cx - m_detail2->boundingRect().width() / 2, m_detailY + 46);
}

void InventoryView::hide()
{
    qDeleteAll(m_items);
    m_items.clear();
    m_rects.clear();
    m_tiles.clear();
    m_cursor = nullptr;
    m_detail = m_detail2 = nullptr;
    m_back = nullptr;
    m_visible = false;
}

int InventoryView::tileAt(QPointF p) const
{
    if (!m_visible)
        return -1;
    for (int i = 0; i < m_rects.size(); ++i)
        if (m_rects[i].contains(p))
            return i;
    return -1;
}

bool InventoryView::backAt(QPointF p) const
{
    return m_visible && m_back && m_back->rect().contains(p);
}
