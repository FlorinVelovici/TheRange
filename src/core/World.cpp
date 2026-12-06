#include "core/World.h"
#include <algorithm>
#include "entities/Entity.h"

World::World(QGraphicsScene *scene) : m_scene(scene) {}

World::~World() = default;

void World::addEntity(std::unique_ptr<Entity> e, int z)
{
    if (m_scene)
        e->attach(m_scene, z);
    // Adding to m_entities while iterating it would invalidate the loop.
    (m_updating ? m_pending : m_entities).push_back(std::move(e));
}

void World::update(double dt, const Frame &frame)
{
    m_updating = true;
    for (auto &e : m_entities)
        if (!e->isDead())
            e->update(dt, frame);
    m_updating = false;

    for (auto &e : m_pending)
        m_entities.push_back(std::move(e));
    m_pending.clear();

    for (auto &e : m_entities)
        e->syncSprite();
}

void World::sweep()
{
    m_entities.erase(std::remove_if(m_entities.begin(), m_entities.end(),
                                    [](const auto &e) { return e->isDead(); }),
                     m_entities.end());
}

void World::clear()
{
    m_entities.clear();
    m_pending.clear();
}
