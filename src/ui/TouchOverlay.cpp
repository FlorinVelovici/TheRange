#include "ui/TouchOverlay.h"
#include <QFont>
#include <QPainter>
#include "art/Art.h"
#include "core/Balance.h"
#include "systems/TouchControls.h"

TouchOverlay::TouchOverlay(const TouchControls &controls) : m_controls(controls)
{
    setZValue(90);
}

QRectF TouchOverlay::boundingRect() const
{
    const double side = m_controls.sideRoom();
    return {-side, 0, Balance::kSceneWidth + 2 * side, Balance::kSceneHeight};
}

void TouchOverlay::paint(QPainter *p, const QStyleOptionGraphicsItem *, QWidget *)
{
    if (!m_controls.inSide())
        paintControls(p);
}

void TouchOverlay::paintControls(QPainter *p) const
{
    p->setRenderHint(QPainter::Antialiasing);
    for (const auto &b : m_controls.buttons()) {
        const bool down = m_controls.buttonDown(b.action);
        QColor c(255, 255, 255);
        QString sprite;
        switch (b.action) {
        case Action::Speeder:   c = shipColor(ShipType::Speeder);   sprite = "speeder"; break;
        case Action::Bomber:    c = shipColor(ShipType::Bomber);    sprite = "bomber"; break;
        case Action::Destroyer: c = shipColor(ShipType::Destroyer); sprite = "destroyer"; break;
        case Action::Nuke:      c = m_nukeReady ? QColor(255, 170, 60) : QColor(150, 120, 90); break;
        default: break;
        }
        const bool current = (b.action == Action::Speeder && m_ship == ShipType::Speeder)
                          || (b.action == Action::Bomber && m_ship == ShipType::Bomber)
                          || (b.action == Action::Destroyer && m_ship == ShipType::Destroyer);
        QColor fill = c;
        fill.setAlpha(down ? 150 : 70);
        p->setPen(QPen(c.lighter(current ? 140 : 110), current ? 8 : 4));
        p->setBrush(fill);
        p->drawEllipse(b.center, b.radius, b.radius);
        p->setOpacity(down ? 1.0 : 0.8);
        if (!sprite.isEmpty()) {
            const QPixmap pm = Art::get(sprite).pixmap;
            const QSizeF s = QSizeF(pm.size()).scaled(QSizeF(b.radius * 1.2, b.radius * 1.2), Qt::KeepAspectRatio);
            p->drawPixmap(QRectF(b.center - QPointF(s.width() / 2, s.height() / 2), s), pm, pm.rect());
        } else if (b.action == Action::Nuke) {
            QFont f;
            f.setPixelSize(30);
            f.setBold(true);
            p->setFont(f);
            p->setPen(Qt::white);
            p->drawText(QRectF(b.center - QPointF(b.radius, b.radius), QSizeF(2 * b.radius, 2 * b.radius)),
                        Qt::AlignCenter, "NUKE");
        } else if (b.action == Action::Pause) {
            p->setPen(Qt::NoPen);
            p->setBrush(Qt::white);
            p->drawRect(QRectF(b.center + QPointF(-14, -16), QSizeF(9, 32)));
            p->drawRect(QRectF(b.center + QPointF(5, -16), QSizeF(9, 32)));
        }
        p->setOpacity(1.0);
    }
    if (m_controls.stickActive()) {
        const QPointF o = m_controls.stickOrigin();
        p->setPen(QPen(QColor(255, 255, 255, 140), 4));
        p->setBrush(QColor(255, 255, 255, 40));
        p->drawEllipse(o, TouchControls::kStickRadius, TouchControls::kStickRadius);
        p->setBrush(QColor(255, 255, 255, 150));
        p->drawEllipse(m_controls.stickKnob(), 48, 48);
    }
}
