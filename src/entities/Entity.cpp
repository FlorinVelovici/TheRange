#include "entities/Entity.h"
#include <QBrush>
#include <QGraphicsEllipseItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QHash>
#include <QPen>
#include <QTransform>
#include "art/Art.h"
#include "core/Balance.h"

namespace {
// Scaling a big PNG every time an entity spawns is slow; cache per size.
QPixmap scaledPixmap(const QString &name, QSizeF size)
{
    static QHash<QString, QPixmap> cache;
    const QString key = QString("%1@%2x%3%4").arg(name).arg(size.width()).arg(size.height()).arg(Art::cacheTag());
    auto it = cache.find(key);
    if (it == cache.end())
        it = cache.insert(key, Art::get(name).pixmap.scaled(size.toSize(), Qt::KeepAspectRatio,
                                                            Qt::SmoothTransformation));
    return *it;
}
} // namespace

QRectF Entity::hitbox() const
{
    const QSizeF s = m_size * Balance::kHitboxScale;
    return {center() - QPointF(s.width() / 2, s.height() / 2), s};
}

Entity::~Entity()
{
    delete m_sprite;   // removes itself from the scene
    delete m_shadow;
}

void Entity::attach(QGraphicsScene *scene, int z)
{
    if (m_sprite)
        return;
    // Created even if unused now: switching ship can turn it on later.
    m_shadow = new QGraphicsEllipseItem;
    m_shadow->setPen(Qt::NoPen);
    m_shadow->setBrush(QColor(20, 0, 20, 90));
    m_shadow->setZValue(z - 1);
    scene->addItem(m_shadow);
    m_sprite = new QGraphicsPixmapItem;
    m_sprite->setZValue(z);
    scene->addItem(m_sprite);
    applyPixmap();
    syncSprite();
}

void Entity::syncSprite()
{
    if (!m_sprite)
        return;

    m_sprite->setPos(m_pos.x(), m_pos.y() + m_pose.offsetY);
    m_sprite->setOpacity(m_opacity);

    // Rotate/scale around the feet, so leaning looks like leaning.
    const QPointF pivot(m_size.width() / 2, m_size.height());
    QTransform t;
    t.translate(pivot.x(), pivot.y());
    t.rotate(m_pose.rotation);
    t.scale(m_pose.scaleX, m_pose.scaleY);
    t.translate(-pivot.x(), -pivot.y());
    m_sprite->setTransform(t);

    m_shadow->setVisible(m_hasShadow);
    if (m_hasShadow) {
        // Shadow stays on the ground and shrinks while the sprite is lifted.
        const double lift = qBound(0.0, -m_pose.offsetY / 20.0, 0.5);
        const double w = m_size.width() * 0.62 * (1.0 - lift);
        const double h = m_size.width() * 0.14 * (1.0 - lift);
        const QPointF f = feet();
        m_shadow->setRect(f.x() - w / 2, f.y() - h / 2, w, h);
        m_shadow->setOpacity(m_opacity);
    }
}

void Entity::setSprite(const QString &name, QSizeF size)
{
    m_resource = name;
    m_pixmap = {};
    m_size = size;
    applyPixmap();
}

void Entity::setSprite(const QPixmap &pixmap, QSizeF size)
{
    m_resource.clear();
    m_pixmap = pixmap;
    m_size = size;
    applyPixmap();
}

void Entity::applyPixmap()
{
    if (!m_sprite)
        return;
    QPixmap pm;
    if (!m_resource.isEmpty())
        pm = scaledPixmap(m_resource, m_size);
    else if (!m_pixmap.isNull())
        pm = m_pixmap.scaled(m_size.toSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    else
        return;
    m_sprite->setPixmap(pm);
    // KeepAspectRatio may leave the image smaller than the box: centre it
    // horizontally and stand it on the bottom edge (where the feet are).
    m_sprite->setOffset((m_size.width() - pm.width()) / 2.0, m_size.height() - pm.height());
}
