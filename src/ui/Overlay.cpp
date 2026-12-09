#include "ui/Overlay.h"
#include <QBrush>
#include <QFont>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include "ui/OutlinedText.h"
#include <QPen>
#include "art/Art.h"
#include "core/Balance.h"
#include "core/Types.h"
#include "ui/MenuModel.h"

namespace {
constexpr int kZ = 1100;
constexpr double kOptionHeight = 74;
constexpr double kOptionWidth = 640;
constexpr double kSceneBottom = 1060;   // keep the last option above this
const QColor kInk(20, 10, 30);
const QColor kAccent(255, 200, 90);
} // namespace

Overlay::Overlay(QGraphicsScene *scene) : m_scene(scene) {}

Overlay::~Overlay()
{
    clearItems();
}

void Overlay::clearItems()
{
    qDeleteAll(m_items);
    m_items.clear();
    m_optionTexts.clear();
    m_optionRects.clear();
    m_highlight = nullptr;
}

QGraphicsSimpleTextItem *Overlay::addText(const QString &text, int px, bool bold, const QColor &color,
                                          bool mono)
{
    auto *t = new OutlinedText;
    t->setText(text);
    m_scene->addItem(t);
    QFont f(mono ? "monospace" : "sans-serif");
    if (mono)
        f.setStyleHint(QFont::Monospace);
    f.setPixelSize(px);
    f.setBold(bold);
    t->setFont(f);
    t->setBrush(color);
    if (mono)
        t->setPen(Qt::NoPen);   // on a dark panel already; outlines blur small text
    else
        t->setPen(QPen(kInk, px >= 80 ? 4 : 1.2));
    t->setZValue(kZ + 2);
    m_items << t;
    return t;
}

void Overlay::show(const QString &title, const QColor &titleColor, const QString &body,
                   const MenuModel &menu, bool legend)
{
    clearItems();
    m_visible = true;
    m_body = body;
    const double cx = Balance::kSceneWidth / 2;

    auto *dim = m_scene->addRect(0, 0, Balance::kSceneWidth, Balance::kSceneHeight, QPen(Qt::NoPen),
                                 QColor(16, 8, 28, 175));
    dim->setZValue(kZ);
    m_items << dim;

    auto *t = addText(title, 120, true, titleColor);
    t->setPos(cx - t->boundingRect().width() / 2, 110);
    double y = 280;

    if (legend && !m_large) {   // on a phone the room goes to bigger options
        // The core rule at a glance: character -> the enemy it destroys.
        const ShipType ships[] = {ShipType::Speeder, ShipType::Bomber, ShipType::Destroyer};
        const EnemyKind kinds[] = {EnemyKind::Small, EnemyKind::Medium, EnemyKind::Big};
        for (int i = 0; i < 3; ++i) {
            const double x0 = cx - 600 + i * 420;
            const QColor c = shipColor(ships[i]);
            auto *card = m_scene->addRect(x0, y, 360, 150, QPen(c, 4), QColor(c.darker(300).red(),
                                          c.darker(300).green(), c.darker(300).blue(), 200));
            card->setZValue(kZ + 1);
            m_items << card;
            auto addIcon = [&](const QString &art, double x) {
                auto *pm = m_scene->addPixmap(Art::get(art).pixmap.scaled(96, 96, Qt::KeepAspectRatio,
                                                                          Qt::SmoothTransformation));
                pm->setPos(x, y + 12);
                pm->setZValue(kZ + 2);
                m_items << pm;
            };
            addIcon(Balance::ship(ships[i]).sprite, x0 + 24);
            addIcon(Balance::enemy(kinds[i]).sprite, x0 + 240);
            auto *arrow = addText(QString::fromUtf8("→"), 56, true, Qt::white);
            arrow->setPos(x0 + 180 - arrow->boundingRect().width() / 2, y + 26);
            auto *name = addText(QString(shipName(ships[i])).toUpper(), 26, true, c.lighter(120));
            name->setPos(x0 + 180 - name->boundingRect().width() / 2, y + 112);
        }
        y += 200;
    }

    if (!body.isEmpty()) {
        // Tables line up in monospace; a panel keeps it readable over the art.
        auto *b = addText(body, 30, false, QColor(240, 232, 245), true);
        const QRectF br = b->boundingRect();
        b->setPos(cx - br.width() / 2, y + 28);
        auto *panel = m_scene->addRect(cx - br.width() / 2 - 40, y, br.width() + 80, br.height() + 56,
                                       QPen(QColor(255, 255, 255, 40), 2), QColor(16, 8, 28, 220));
        panel->setZValue(kZ + 1);
        m_items << panel;
        y += br.height() + 56 + 40;
    }

    m_optionsTop = y;
    m_highlight = m_scene->addRect({}, QPen(kAccent, 4), QColor(90, 50, 30, 200));
    m_highlight->setZValue(kZ + 1);
    m_items << m_highlight;
    // Long menus (Settings) are packed tighter so they still fit on screen.
    const double tallest = m_large ? kOptionHeight * 1.35 : kOptionHeight;
    const double width = m_large ? kOptionWidth * 1.4 : kOptionWidth;
    const double h = menu.count() > 0 ? qBound(50.0, (kSceneBottom - y) / menu.count(), tallest) : tallest;
    for (int i = 0; i < menu.count(); ++i) {
        m_optionRects << QRectF(cx - width / 2, y + i * h, width, h - 10);
        m_optionTexts << addText({}, h < 64 ? 32 : h < 84 ? 40 : 48, true, Qt::white);
    }
    refresh(menu);
}

void Overlay::refresh(const MenuModel &menu)
{
    if (!m_visible)
        return;
    for (int i = 0; i < m_optionTexts.size() && i < menu.count(); ++i) {
        auto *t = m_optionTexts[i];
        const bool sel = i == menu.selectedIndex();
        // Called every frame: set only what changed (each set redraws the text).
        if (t->text() != menu.options()[i].label)
            t->setText(menu.options()[i].label);
        const QBrush brush(sel ? kAccent : QColor(225, 215, 235));
        if (t->brush() != brush)
            t->setBrush(brush);
        const QRectF r = m_optionRects[i];
        t->setPos(r.center().x() - t->boundingRect().width() / 2, r.center().y() - t->boundingRect().height() / 2);
        if (sel && m_highlight->rect() != r)
            m_highlight->setRect(r);
    }
    m_highlight->setVisible(menu.count() > 0);
}

int Overlay::optionAt(QPointF p) const
{
    if (!m_visible)
        return -1;
    for (int i = 0; i < m_optionRects.size(); ++i)
        if (m_optionRects[i].contains(p))
            return i;
    return -1;
}

void Overlay::hide()
{
    clearItems();
    m_visible = false;
}
