#pragma once
#include <memory>
#include <vector>
#include "entities/Entity.h"

struct Frame;
class QGraphicsScene;

// Owns every entity. Entities are only ever destroyed in sweep(), after the
// whole frame has been updated, so nothing is deleted while still in use.
class World
{
public:
    explicit World(QGraphicsScene *scene = nullptr);
    ~World();

    template <typename T>
    T *add(std::unique_ptr<T> e, int z = 0)
    {
        T *raw = e.get();
        addEntity(std::move(e), z);
        return raw;
    }

    void update(double dt, const Frame &frame);
    void sweep();   // removes dead entities
    void clear();

    const std::vector<std::unique_ptr<Entity>> &entities() const { return m_entities; }

    // Living entities of one type, e.g. world.all<Enemy>().
    template <typename T>
    std::vector<T *> all() const
    {
        std::vector<T *> out;
        for (const auto &e : m_entities)
            if (auto *t = dynamic_cast<T *>(e.get()); t && !e->isDead())
                out.push_back(t);
        return out;
    }

private:
    void addEntity(std::unique_ptr<Entity> e, int z);

    QGraphicsScene *m_scene;
    std::vector<std::unique_ptr<Entity>> m_entities;
    std::vector<std::unique_ptr<Entity>> m_pending;   // added during update
    bool m_updating = false;
};
