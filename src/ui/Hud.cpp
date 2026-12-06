#include "ui/Hud.h"
#include <QBrush>
#include <QFont>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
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

QGraphicsSimpleTextItem *text(QGraphicsScene *scene, int px, bool bold, QPointF pos)
{
    auto *t = scene->addSimpleText({});
    QFont f("sans-serif", px);
    f.setPixelSize(px);
    f.setBold(bold);
    t->setFont(f);
    t->setBrush(Qt::white);
    t->setPen(QPen(QColor(20, 10, 30), 1.2));
    t->setPos(pos);
    t->setZValue(kZ);
    return t;
}
} // namespace

Hud::Hud(QGraphicsScene *scene) : m_scene(scene)
{
    m_score = text(scene, 44, true, {32, 20});
    m_mode = text(scene, 22, true, {34, 104});

    // Character card, bottom-left.
    m_card = scene->addRect(24, 960, 380, 96, QPen(Qt::NoPen));
    m_card->setZValue(kZ - 1);
    m_ship = text(scene, 34, true, {44, 972});
    m_target = text(scene, 24, false, {44, 1014});
    m_targetIcon = scene->addPixmap({});
    m_targetIcon->setPos(320, 972);
    m_targetIcon->setZValue(kZ);
}

void Hud::reset(int maxHealth, const QString &modeName)
{
    qDeleteAll(m_pips);
    m_pips.clear();
    for (int i = 0; i < maxHealth; ++i) {
        auto *pip = m_scene->addRect(32 + i * 40, 82, 30, 14, QPen(QColor(20, 10, 30), 3));
        pip->setZValue(kZ);
        m_pips << pip;
    }
    m_mode->setText(modeName.toUpper() + "   1 / 2 / 3 to change");
    m_shownShip = -1;
}

void Hud::update(const Player &player, const Score &score)
{
    m_score->setText(QString::number(score.points));

    for (int i = 0; i < m_pips.size(); ++i)
        m_pips[i]->setBrush(i < player.health() ? QColor(255, 80, 100) : QColor(60, 40, 70, 160));

    if (int(player.ship()) != m_shownShip) {
        m_shownShip = int(player.ship());
        const QColor c = shipColor(player.ship());
        QColor bg = c.darker(300);
        bg.setAlpha(190);
        m_card->setBrush(bg);
        m_card->setPen(QPen(c, 4));
        m_ship->setText(QString(shipName(player.ship())).toUpper());
        m_ship->setBrush(c.lighter(120));
        const EnemyKind target = targetOf(player.ship());
        m_target->setText(QString("destroys %1 enemies").arg(QString(enemyName(target)).toLower()));
        const QString art = Balance::enemy(target).sprite;
        m_targetIcon->setPixmap(Art::get(art).pixmap.scaled(72, 72, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}
