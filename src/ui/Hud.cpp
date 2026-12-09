#include "ui/Hud.h"
#include <QBrush>
#include <QFont>
#include <QGraphicsItemGroup>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include "ui/OutlinedText.h"
#include <QPen>
#include "art/Art.h"
#include "core/Balance.h"
#include "entities/Player.h"
#include "systems/Combat.h"
#include "systems/Rules.h"

namespace {
constexpr int kZ = 1000;

EnemyKind targetOf(ShipType t)
{
    switch (t) {
    case ShipType::Speeder:   return EnemyKind::Small;
    case ShipType::Bomber:    return EnemyKind::Medium;
    case ShipType::Destroyer: return EnemyKind::Big;
    }
    return EnemyKind::Small;
}

// Qt repaints (and, for cached texts, re-renders) an item on every set,
// even to the same value: the HUD sets things every frame, so only on change.
void setTextIf(QGraphicsSimpleTextItem *t, const QString &text)
{
    if (t->text() != text)
        t->setText(text);
}

void setBrushIf(QAbstractGraphicsShapeItem *t, const QBrush &brush)
{
    if (t->brush() != brush)
        t->setBrush(brush);
}

template <typename... Args>
void setRectIf(QGraphicsRectItem *t, Args... args)
{
    const QRectF r(args...);
    if (t->rect() != r)
        t->setRect(r);
}

QGraphicsSimpleTextItem *text(QGraphicsScene *scene, int px, bool bold, QPointF pos)
{
    auto *t = new OutlinedText;
    scene->addItem(t);
    QFont f("sans-serif", px);
    f.setPixelSize(px);
    f.setBold(bold);
    t->setFont(f);
    setBrushIf(t, Qt::white);
    t->setPen(QPen(QColor(20, 10, 30), 1.2));
    t->setPos(pos);
    t->setZValue(kZ);
    return t;
}
} // namespace

template <typename T>
T *Hud::own(T *item)
{
    m_root->addToGroup(item);
    return item;
}

Hud::Hud(QGraphicsScene *scene) : m_scene(scene)
{
    // One group for everything: hiding it hides the HUD, and items hidden
    // on their own (boss bar, banners) stay hidden when it comes back.
    m_root = new QGraphicsItemGroup;
    m_root->setZValue(kZ);
    scene->addItem(m_root);

    m_score = own(text(scene, 44, true, {32, 20}));
    m_mode = own(text(scene, 22, true, {34, 104}));
    m_combo = own(text(scene, 32, true, {34, 136}));
    m_comboBar = own(scene->addRect(34, 176, 0, 6, QPen(Qt::NoPen), QColor(255, 200, 90)));

    // Colour chain, under the combo (the nuke meter sits beside the card).
    for (int i = 0; i < ColorChain::kLength; ++i)
        m_chainPips << own(scene->addRect(34 + i * 30, 232, 22, 22, QPen(QColor(20, 20, 30), 3)));
    m_chainText = own(text(scene, 22, true, {130, 228}));

    // Character card, bottom-left.
    m_card = own(scene->addRect(24, 960, 380, 96, QPen(Qt::NoPen)));
    m_card->setZValue(kZ - 1);
    m_ship = own(text(scene, 34, true, {44, 972}));
    m_target = own(text(scene, 24, false, {44, 1014}));
    m_targetIcon = own(scene->addPixmap({}));
    m_targetIcon->setPos(320, 972);
    m_targetIcon->setZValue(kZ);

    // Boss bar, top centre.
    m_bossName = own(text(scene, 30, true, {0, 14}));
    setTextIf(m_bossName, "NEMESIS");
    setBrushIf(m_bossName, QColor(255, 120, 140));
    m_bossName->setPos(960 - m_bossName->boundingRect().width() / 2, 14);
    m_bossFrame = own(scene->addRect(560, 56, 800, 30, QPen(QColor(20, 10, 30), 4), QColor(40, 10, 30, 200)));
    m_bossFrame->setZValue(kZ);
    m_descentBack = own(scene->addRect(560, 92, 800, 8, QPen(Qt::NoPen), QColor(40, 10, 30, 160)));
    m_descentBack->setZValue(kZ);
    m_descent = own(scene->addRect(560, 92, 0, 8, QPen(Qt::NoPen), QColor(255, 200, 80)));
    m_descent->setZValue(kZ);

    // Nuke card, next to the character card.
    m_nukeCard = own(scene->addRect(420, 960, 330, 96, QPen(QColor(255, 120, 50), 4), QColor(70, 20, 10, 190)));
    m_nukeCard->setZValue(kZ - 1);
    m_nukeText = own(text(scene, 30, true, {440, 972}));
    m_nukeBarBack = own(scene->addRect(440, 1020, 290, 18, QPen(QColor(20, 10, 30), 3), QColor(40, 20, 20, 200)));
    m_nukeBarBack->setZValue(kZ);
    m_nukeBar = own(scene->addRect(440, 1020, 0, 18, QPen(Qt::NoPen), QColor(255, 150, 50)));
    m_nukeBar->setZValue(kZ);

    m_bannerTitle = own(text(scene, 120, true, {}));
    m_bannerSub = own(text(scene, 40, true, {}));
    m_bannerTitle->setPen(QPen(QColor(20, 10, 30), 4));

    m_tipBack = own(scene->addRect(0, 0, 0, 0, QPen(Qt::NoPen), QColor(20, 10, 30, 190)));
    m_tipBack->setZValue(kZ - 1);
    m_tipTitle = own(text(scene, 44, true, {}));
    m_tipSub = own(text(scene, 28, false, {}));
    m_hintBack = own(scene->addRect(0, 0, 0, 0, QPen(Qt::NoPen), QColor(20, 10, 30, 200)));
    m_hintBack->setZValue(kZ - 1);
    m_hint = own(text(scene, 30, true, {44, 906}));
    m_powers = own(text(scene, 28, true, {34, 192}));
    setBrushIf(m_powers, QColor(140, 230, 255));

    m_progress = own(text(scene, 30, true, {0, 18}));
    m_progressBack = own(scene->addRect(710, 60, 500, 12, QPen(QColor(20, 10, 30), 3), QColor(40, 20, 50, 180)));
    m_progressBack->setZValue(kZ);
    m_progressBar = own(scene->addRect(710, 60, 0, 12, QPen(Qt::NoPen), QColor(140, 230, 160)));
    m_progressBar->setZValue(kZ);
    // Heat bars: one per character, just above the character card.
    for (int i = 0; i < 3; ++i) {
        auto *back = own(scene->addRect(780 + i * 120, 1022, 100, 18, QPen(QColor(20, 10, 30), 3), QColor(40, 20, 40, 200)));
        back->setZValue(kZ);
        m_heatBacks << back;
        auto *bar = own(scene->addRect(780 + i * 120, 1022, 0, 18, QPen(Qt::NoPen), shipColor(ShipType(i))));
        bar->setZValue(kZ);
        m_heatBars << bar;
    }
    m_heatText = own(text(scene, 26, true, {780, 980}));
    setTextIf(m_heatText, "HEAT");

    updateBoss(0, 0, 0);
    updateNuke(false, 0, 0);
    progress({});
    const double none[3] = {0, 0, 0};
    const bool cool[3] = {false, false, false};
    heat(false, none, cool, 0);
    banner({});
    tip({});
    hint({});
}

void Hud::updateBoss(int hp, int maxHp, double descent01)
{
    const bool visible = maxHp > 0;
    for (auto *item : std::initializer_list<QGraphicsItem *>{m_bossName, m_bossFrame, m_descentBack, m_descent})
        item->setVisible(visible);
    if (m_bossSegments.size() != maxHp) {
        qDeleteAll(m_bossSegments);
        m_bossSegments.clear();
        const double gap = 6, w = maxHp > 0 ? (800 - gap * (maxHp + 1)) / maxHp : 0;
        for (int i = 0; i < maxHp; ++i) {
            auto *seg = own(m_scene->addRect(560 + gap + i * (w + gap), 61, w, 20, QPen(Qt::NoPen)));
            seg->setZValue(kZ);
            m_bossSegments << seg;
        }
    }
    for (int i = 0; i < m_bossSegments.size(); ++i)
        setBrushIf(m_bossSegments[i], i < hp ? QColor(230, 40, 70) : QColor(80, 30, 50, 120));
    setRectIf(m_descent, 560, 92, 800 * qBound(0.0, descent01, 1.0), 8);
    // Turns red in the last quarter.
    setBrushIf(m_descent, descent01 > 0.75 ? QColor(255, 60, 60) : QColor(255, 200, 80));
}

void Hud::updateNuke(bool visible, int nukes, double charge01, const QString &key)
{
    for (auto *item : std::initializer_list<QGraphicsItem *>{m_nukeCard, m_nukeText, m_nukeBarBack, m_nukeBar})
        item->setVisible(visible);
    if (!visible)
        return;
    setTextIf(m_nukeText, nukes > 0 ? QString("NUKE x%1   %2").arg(nukes).arg(key.toUpper()) : QString("NUKE charging"));
    setBrushIf(m_nukeText, nukes > 0 ? QColor(255, 210, 120) : QColor(200, 170, 160));
    setRectIf(m_nukeBar, 440, 1020, 290 * qBound(0.0, charge01, 1.0), 18);
}

void Hud::banner(const QString &title, const QString &subtitle, const QColor &color)
{
    // An empty line only hides its text: keeping it means a blinking banner
    // does not redraw its outlined text every time it comes back.
    if (!title.isEmpty()) {
        setTextIf(m_bannerTitle, title);
        setBrushIf(m_bannerTitle, color);
        m_bannerTitle->setPos(960 - m_bannerTitle->boundingRect().width() / 2, 380);
    }
    if (!subtitle.isEmpty()) {
        setTextIf(m_bannerSub, subtitle);
        m_bannerSub->setPos(960 - m_bannerSub->boundingRect().width() / 2, 530);
    }
    m_bannerTitle->setVisible(!title.isEmpty());
    m_bannerSub->setVisible(!subtitle.isEmpty());
}

void Hud::reset(int maxHealth, const QString &modeName, bool touch)
{
    qDeleteAll(m_pips);
    m_pips.clear();
    for (int i = 0; i < maxHealth; ++i) {
        auto *pip = own(m_scene->addRect(32 + i * 40, 82, 30, 14, QPen(QColor(20, 10, 30), 3)));
        pip->setZValue(kZ);
        m_pips << pip;
    }
    setTextIf(m_mode, touch ? modeName.toUpper() : modeName.toUpper() + "   Esc: pause");
    m_shownShip = -1;
    m_shownCombo = -1;
}

void Hud::tip(const QString &title, const QString &subtitle, const QColor &color)
{
    setTextIf(m_tipTitle, title);
    setBrushIf(m_tipTitle, color);
    m_tipTitle->setPos(960 - m_tipTitle->boundingRect().width() / 2, 150);
    setTextIf(m_tipSub, subtitle);
    setBrushIf(m_tipSub, QColor(240, 230, 250));
    m_tipSub->setPos(960 - m_tipSub->boundingRect().width() / 2, 212);
    const double w = qMax(m_tipTitle->boundingRect().width(), m_tipSub->boundingRect().width()) + 60;
    setRectIf(m_tipBack, 960 - w / 2, 136, w, subtitle.isEmpty() ? 84 : 126);
    m_tipTitle->setVisible(!title.isEmpty());
    m_tipSub->setVisible(!title.isEmpty() && !subtitle.isEmpty());
    m_tipBack->setVisible(!title.isEmpty());
}

void Hud::hint(const QString &text, const QColor &color)
{
    setTextIf(m_hint, text);
    setBrushIf(m_hint, color);
    setRectIf(m_hintBack, 24, 898, m_hint->boundingRect().width() + 40, 52);
    m_hint->setVisible(!text.isEmpty());
    m_hintBack->setVisible(!text.isEmpty());
}

void Hud::powers(const QString &text)
{
    if (m_powers->text() != text)
        setTextIf(m_powers, text);
}

void Hud::setBossName(const QString &name)
{
    setTextIf(m_bossName, name);
    m_bossName->setPos(960 - m_bossName->boundingRect().width() / 2, 14);
}

void Hud::setVisible(bool on)
{
    m_root->setVisible(on);
}

void Hud::update(const Player &player, const Score &score)
{
    setTextIf(m_score, QString::number(score.points));

    // Combo: chain and multiplier, with the time left to keep it going.
    const int chain = score.combo.chain();
    if (chain != m_shownCombo) {
        m_shownCombo = chain;
        const int m = score.combo.multiplier();
        setTextIf(m_combo, chain >= 2 ? (m > 1 ? QString("COMBO %1   x%2").arg(chain).arg(m)
                                             : QString("COMBO %1").arg(chain))
                                    : QString());
        setBrushIf(m_combo, m >= 3 ? QColor(255, 120, 80) : m == 2 ? QColor(255, 200, 90) : QColor(240, 230, 250));
    }
    m_comboBar->setVisible(chain >= 2);
    setRectIf(m_comboBar, 34, 176, 220 * score.combo.timeLeft01(), 6);

    for (int i = 0; i < m_pips.size(); ++i)
        setBrushIf(m_pips[i], i < player.health() ? QColor(255, 80, 100) : QColor(60, 40, 70, 160));

    const ColorChain &cc = score.chain;
    const QColor cc_color = shipColor(cc.color());
    for (int i = 0; i < m_chainPips.size(); ++i)
        setBrushIf(m_chainPips[i], i < cc.count() ? cc_color : QColor(60, 40, 70, 140));
    setTextIf(m_chainText, cc.level() > 0 ? QString("CHAIN %1").arg(cc.level()) : QString("chain"));
    setBrushIf(m_chainText, cc.level() > 0 ? QColor(255, 230, 120) : QColor(200, 190, 210, 160));

    if (int(player.ship()) != m_shownShip) {
        m_shownShip = int(player.ship());
        const QColor c = shipColor(player.ship());
        QColor bg = c.darker(300);
        bg.setAlpha(190);
        setBrushIf(m_card, bg);
        m_card->setPen(QPen(c, 4));
        setTextIf(m_ship, QString(shipName(player.ship())).toUpper());
        setBrushIf(m_ship, c.lighter(120));
        const EnemyKind target = targetOf(player.ship());
        static const char *const kColours[] = {"cyan", "magenta", "orange"};
        setTextIf(m_target, QString("destroys %1 enemies").arg(kColours[int(player.ship())]));
        const QString art = Balance::enemy(target).sprite;
        m_targetIcon->setPixmap(Art::get(art).pixmap.scaled(72, 72, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

void Hud::progress(const QString &text, double fraction01)
{
    const bool on = !text.isEmpty();
    m_progress->setVisible(on);
    m_progressBack->setVisible(on);
    m_progressBar->setVisible(on);
    if (!on)
        return;
    if (m_progress->text() != text) {
        setTextIf(m_progress, text);
        m_progress->setPos(960 - m_progress->boundingRect().width() / 2, 18);
    }
    setRectIf(m_progressBar, 710, 60, 500 * qBound(0.0, fraction01, 1.0), 12);
}

void Hud::heat(bool visible, const double heat01[3], const bool overheated[3], int current)
{
    m_heatText->setVisible(visible);
    for (int i = 0; i < 3; ++i) {
        m_heatBacks[i]->setVisible(visible);
        m_heatBars[i]->setVisible(visible);
        if (!visible)
            continue;
        setRectIf(m_heatBars[i], 780 + i * 120, 1022, 100 * qBound(0.0, heat01[i], 1.0), 18);
        setBrushIf(m_heatBars[i], overheated[i] ? QColor(255, 60, 60) : shipColor(ShipType(i)));
        m_heatBacks[i]->setPen(QPen(i == current ? QColor(255, 255, 255) : QColor(20, 10, 30), 3));
    }
    if (visible)
        setTextIf(m_heatText, overheated[current] ? "OVERHEATED - switch!" : "HEAT");
    if (visible)
        setBrushIf(m_heatText, overheated[current] ? QColor(255, 90, 80) : QColor(255, 200, 150));
}
