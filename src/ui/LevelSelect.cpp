#include "ui/LevelSelect.h"
#include <QBrush>
#include <QFont>
#include <QGraphicsPathItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include "ui/OutlinedText.h"
#include <QPainterPath>
#include <QPen>
#include <QStringList>
#include <QtMath>
#include "core/Balance.h"

namespace {
constexpr int kZ = 1100;
constexpr double kGridX = 520, kGridY = 178;
constexpr double kCellW = 250, kCellH = 106, kGapX = 22, kGapY = 14;   // six worlds fit above the details
const QColor kInk(20, 10, 30);
const QColor kAccent(255, 200, 90);

QColor worldColor(int world)
{
    static const QColor kColors[kWorldCount] = {{230, 150, 210}, {140, 210, 255}, {140, 230, 110},
                                                {255, 130, 70}, {180, 140, 255}, {120, 230, 220}};
    return kColors[qBound(1, world, kWorldCount) - 1];
}

QPainterPath star(QPointF c, double r)
{
    QPainterPath p;
    for (int i = 0; i < 10; ++i) {
        const double a = -M_PI / 2 + i * M_PI / 5;
        const double rr = i % 2 ? r * 0.45 : r;
        const QPointF pt = c + QPointF(qCos(a) * rr, qSin(a) * rr);
        if (i == 0)
            p.moveTo(pt);
        else
            p.lineTo(pt);
    }
    p.closeSubpath();
    return p;
}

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

LevelSelectView::LevelSelectView(QGraphicsScene *scene) : m_scene(scene) {}

LevelSelectView::~LevelSelectView()
{
    hide();
}

QRectF LevelSelectView::cellRect(int level)
{
    const int c = LevelGridModel::column(level), r = LevelGridModel::row(level);
    return {kGridX + c * (kCellW + kGapX), kGridY + r * (kCellH + kGapY), kCellW, kCellH};
}

QGraphicsSimpleTextItem *LevelSelectView::addText(const QString &text, int px, bool bold, const QColor &color)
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

void LevelSelectView::show(const LevelGridModel &model, const QList<CellInfo> &cells, int totalStars)
{
    hide();
    m_visible = true;
    m_cells = cells;
    auto *dim = m_scene->addRect(0, 0, Balance::kSceneWidth, Balance::kSceneHeight, QPen(Qt::NoPen),
                                 QColor(16, 8, 28, 200));
    dim->setZValue(kZ);
    m_items << dim;

    auto *title = addText("LEVELS", 90, true, kAccent);
    title->setPos(Balance::kSceneWidth / 2 - title->boundingRect().width() / 2, 50);
    auto *stars = addText(QString("%1 / %2 stars").arg(totalStars).arg(kLevelCount * 3), 30, true,
                          QColor(255, 225, 120));
    stars->setPos(Balance::kSceneWidth - 120 - stars->boundingRect().width(), 100);

    for (int w = 1; w <= kWorldCount; ++w) {
        const double y = kGridY + (w - 1) * (kCellH + kGapY);
        const bool open = model.unlocked() >= (w - 1) * kLevelsPerWorld + 1;
        auto *n = addText(QString("WORLD %1").arg(w), 24, true, open ? worldColor(w) : QColor(120, 110, 130));
        n->setPos(120, y + 14);
        auto *name = addText(open ? QString(worldName(w)) : QString("? ? ?"), 36, true,
                             open ? worldColor(w).lighter(115) : QColor(120, 110, 130));
        name->setPos(120, y + 44);
    }

    for (int level = 1; level <= kLevelCount; ++level) {
        const LevelInfo &info = levelInfo(level);
        const QRectF r = cellRect(level);
        const bool open = model.canPlay(level);
        const QColor wc = worldColor(info.world);
        QColor fill = open ? wc.darker(420) : QColor(30, 24, 38);
        fill.setAlpha(230);
        QPen border(open ? (info.isBoss() ? QColor(255, 80, 100) : wc) : QColor(70, 62, 80), info.isBoss() ? 5 : 3);
        auto *cell = m_scene->addRect(r, border, fill);
        cell->setZValue(kZ + 1);
        m_items << cell;

        auto *num = addText(QString::number(level), 44, true, open ? QColor(Qt::white) : QColor(110, 100, 120));
        num->setPos(r.left() + 16, r.top() + 8);
        if (open) {
            QString label = info.isBoss() ? QString("BOSS: %1").arg(info.bossName) : QString(info.name);
            auto *name = addText(label, 21, true, info.isBoss() ? QColor(255, 150, 160) : QColor(230, 222, 240));
            if (name->boundingRect().width() > kCellW - 24)
                name->setScale((kCellW - 24) / name->boundingRect().width());
            name->setPos(r.left() + 14, r.bottom() - 34);
            const int s = level - 1 < cells.size() ? cells[level - 1].stars : 0;
            for (int i = 0; i < 3; ++i) {
                auto *st = m_scene->addPath(star(QPointF(r.right() - 100 + i * 36, r.top() + 34), 15),
                                            QPen(kInk, 2), i < s ? QColor(255, 215, 70) : QColor(80, 70, 90));
                st->setZValue(kZ + 3);
                m_items << st;
            }
        } else {
            auto *lock = m_scene->addPath(padlock(r.center() + QPointF(40, 4), 44), QPen(kInk, 2), QColor(120, 110, 130));
            lock->setZValue(kZ + 3);
            m_items << lock;
        }
    }

    m_cursor = m_scene->addRect({}, QPen(kAccent, 6), Qt::NoBrush);
    m_cursor->setZValue(kZ + 4);
    m_items << m_cursor;
    m_detail = addText({}, 34, true, Qt::white);
    m_detail2 = addText({}, 26, false, QColor(220, 210, 235));

    m_back = m_scene->addRect(120, 960, 240, 70, QPen(QColor(255, 255, 255, 80), 3), QColor(50, 30, 60, 220));
    m_back->setZValue(kZ + 1);
    m_items << m_back;
    auto *back = addText("Back", 36, true, QColor(225, 215, 235));
    back->setPos(240 - back->boundingRect().width() / 2, 995 - back->boundingRect().height() / 2);
    refresh(model);
}

void LevelSelectView::refresh(const LevelGridModel &model)
{
    if (!m_visible)
        return;
    const int level = model.selected();
    m_cursor->setRect(cellRect(level).adjusted(-6, -6, 6, 6));
    const LevelInfo &info = levelInfo(level);
    QString line, line2;
    if (!model.canPlay(level)) {
        line = QString("Level %1 is locked").arg(level);
        line2 = QString("clear level %1 to open it").arg(model.unlocked());
    } else {
        line = QString("%1 - %2").arg(level).arg(info.isBoss() ? QString("%1  (boss)").arg(info.bossName)
                                                               : QString(info.name));
        QStringList mech;
        for (int i = 0; i < kMechanicCount; ++i)
            if (info.mechanics & (1u << i))
                mech << mechanicInfo(Mechanic(1u << i)).name;
        const int best = level - 1 < m_cells.size() ? m_cells[level - 1].best : 0;
        line2 = (mech.isEmpty() ? QString("the basics") : mech.join(", "))
              + (best > 0 ? QString("    best %1").arg(best) : QString())
              + (m_touch ? "    tap to play" : "    Enter: play   Esc: back");
    }
    m_detail->setText(line);
    m_detail->setPos(1110 - m_detail->boundingRect().width() / 2, 950);
    m_detail2->setText(line2);
    m_detail2->setPos(1110 - m_detail2->boundingRect().width() / 2, 998);
}

void LevelSelectView::hide()
{
    qDeleteAll(m_items);
    m_items.clear();
    m_cursor = nullptr;
    m_detail = m_detail2 = nullptr;
    m_back = nullptr;
    m_visible = false;
}

int LevelSelectView::levelAt(QPointF p) const
{
    if (!m_visible)
        return 0;
    for (int level = 1; level <= kLevelCount; ++level)
        if (cellRect(level).contains(p))
            return level;
    return 0;
}

bool LevelSelectView::backAt(QPointF p) const
{
    return m_visible && m_back && m_back->rect().contains(p);
}
