#pragma once
#include <QPixmap>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include "fx/ProceduralAnim.h"

class QGraphicsScene;
class QGraphicsPixmapItem;
class QGraphicsEllipseItem;
struct Frame;

// Base for everything that lives in the World. It *has* a sprite instead of
// *being* one, so the logic works (and is testable) without a scene, and an
// entity never deletes itself: it sets dead and the World removes it at the
// end of the frame.
class Entity
{
public:
    virtual ~Entity();

    virtual void update(double dt, const Frame &frame) = 0;

    QPointF pos() const { return m_pos; }        // top-left corner, scene units
    QSizeF size() const { return m_size; }
    QRectF bounds() const { return {m_pos, m_size}; }
    QPointF center() const { return bounds().center(); }
    QPointF feet() const { return {center().x(), bounds().bottom()}; }
    // Smaller than the sprite, centred on it: collisions feel fair.
    QRectF hitbox() const;
    void setPos(QPointF p) { m_pos = p; }
    void setOpacity(double o) { m_opacity = o; }

    bool isDead() const { return m_dead; }
    void kill() { m_dead = true; }

    void attach(QGraphicsScene *scene, int z = 0);   // creates the sprite
    void syncSprite();                             // copies pos/pose to the sprite

protected:
    void setSprite(const QString &artName, QSizeF size);
    void setSprite(const QPixmap &pixmap, QSizeF size);
    void setShadow(bool on) { m_hasShadow = on; }

    QPointF m_pos;
    QSizeF m_size;
    Pose m_pose;            // visual only: never affects collisions
    double m_opacity = 1.0;

private:
    void applyPixmap();

    bool m_dead = false;
    bool m_hasShadow = false;
    QString m_resource;                             // Art name
    QPixmap m_pixmap;                               // when not from a resource
    QGraphicsPixmapItem *m_sprite = nullptr;        // owned by the scene while attached
    QGraphicsEllipseItem *m_shadow = nullptr;
};
