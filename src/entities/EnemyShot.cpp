#include "entities/EnemyShot.h"
#include "core/Balance.h"

EnemyShot::EnemyShot(QPointF center, QPointF velocity, ShipType color, bool meteor)
    : m_velocity(velocity), m_color(color), m_meteor(meteor)
{
    static const char *const kSprites[] = {"orb_speeder", "orb_bomber", "orb_destroyer"};
    static const char *const kMeteors[] = {"meteor_speeder", "meteor_bomber", "meteor_destroyer"};
    if (meteor)
        setSprite(kMeteors[int(color)], {96, 96});
    else
        setSprite(kSprites[int(color)], {64, 64});
    m_pos = center - QPointF(m_size.width() / 2, m_size.height() / 2);
}

void EnemyShot::update(double dt, const Frame &)
{
    m_pos += m_velocity * dt;
    m_pose.rotation += (m_meteor ? 120 : 360) * dt;
    // A meteor starts above the screen: it is gone once it has passed the bottom.
    if (m_meteor ? m_pos.y() > Balance::kSceneHeight
                 : !bounds().intersects({0, 0, Balance::kSceneWidth, Balance::kSceneHeight}))
        kill();
}
