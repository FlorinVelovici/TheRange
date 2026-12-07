#include "entities/EnemyShot.h"
#include "core/Balance.h"

EnemyShot::EnemyShot(QPointF center, QPointF velocity, ShipType color) : m_velocity(velocity), m_color(color)
{
    static const char *const kSprites[] = {"orb_speeder", "orb_bomber", "orb_destroyer"};
    setSprite(kSprites[int(color)], {64, 64});
    m_pos = center - QPointF(m_size.width() / 2, m_size.height() / 2);
}

void EnemyShot::update(double dt, const Frame &)
{
    m_pos += m_velocity * dt;
    m_pose.rotation += 360 * dt;
    if (!bounds().intersects({0, 0, Balance::kSceneWidth, Balance::kSceneHeight}))
        kill();
}
