#include "systems/Combat.h"
#include <QtMath>
#include "core/Balance.h"
#include "core/World.h"
#include "entities/Boss.h"
#include "entities/EnemyShot.h"
#include "entities/Nuke.h"
#include "entities/Enemy.h"
#include "entities/Player.h"
#include "entities/Projectile.h"
#include "fx/Particle.h"
#include "systems/Rules.h"

namespace {
QColor enemyColor(EnemyKind k)
{
    return k == EnemyKind::Boss ? QColor(230, 40, 70) : shipColor(counterOf(k));
}
} // namespace

void Combat::burst(World &world, QPointF at, const QColor &color, int count, double speed, double size)
{
    for (int i = 0; i < count; ++i) {
        const double a = m_rng.generateDouble() * 2 * M_PI;
        const double v = speed * (0.35 + 0.65 * m_rng.generateDouble());
        Particle::Spec spec;
        spec.color = (i % 4 == 0) ? QColor(Qt::white) : color;
        spec.size = size * (0.6 + 0.8 * m_rng.generateDouble());
        spec.lifetime = 0.35 + 0.35 * m_rng.generateDouble();
        spec.gravity = 300;
        world.add(std::make_unique<Particle>(at, QPointF(qCos(a) * v, qSin(a) * v), spec), 12);
    }
}

CombatEvents Combat::resolve(World &world, Player &player, Score &score)
{
    CombatEvents ev;
    const auto enemies = world.all<Enemy>();
    const auto bosses = world.all<Boss>();
    Boss *boss = bosses.empty() ? nullptr : bosses.front();
    const int healthBefore = player.health();

    // Projectiles vs enemies.
    for (Projectile *p : world.all<Projectile>()) {
        if (p->isInert())
            continue;
        for (Enemy *e : enemies) {
            if (e->isDead() || !p->hitbox().intersects(e->hitbox()))
                continue;
            if (canDamage(p->from(), e->kind())) {
                p->kill();
                e->damage(1);
                if (e->isDead()) {
                    burst(world, e->center(), enemyColor(e->kind()), 22, 520, 22);
                    score.points += qRound(Balance::enemy(e->kind()).score * m_mode.scoreMultiplier);
                    ++score.kills;
                } else {
                    burst(world, p->center(), shipColor(p->from()), 6, 260, 14);
                }
            } else {
                // Wrong character: the shot bounces off and does nothing.
                p->ricochet(m_rng.generateDouble());
                burst(world, p->center(), QColor(230, 230, 240), 5, 300, 10);
                ++score.ricochets;
            }
            break;
        }
        // Normal shots bounce off the boss: only the nuke hurts it.
        if (boss && !p->isDead() && !p->isInert() && p->hitbox().intersects(boss->hitbox())) {
            p->ricochet(m_rng.generateDouble());
            burst(world, p->center(), QColor(230, 230, 240), 5, 300, 10);
        }
    }

    // Nukes vs the boss (and the orbs they meet on the way).
    for (Nuke *n : world.all<Nuke>()) {
        for (EnemyShot *o : world.all<EnemyShot>()) {
            if (n->hitbox().intersects(o->hitbox())) {
                o->kill();
                burst(world, o->center(), QColor(230, 40, 70), 10, 320, 14);
            }
        }
        if (boss && !boss->isDead() && !boss->entering() && n->hitbox().intersects(boss->hitbox())) {
            n->kill();
            boss->hit();
            ++ev.nukeHits;
            burst(world, n->center(), QColor(255, 160, 60), 40, 700, 30);
            score.points += qRound(50 * m_mode.scoreMultiplier);
            if (boss->isDead()) {
                ev.bossKilled = true;
                score.points += qRound(Balance::enemy(EnemyKind::Boss).score * m_mode.scoreMultiplier);
                for (int i = 0; i < 4; ++i)
                    burst(world, boss->center(), i % 2 ? QColor(230, 40, 70) : QColor(255, 220, 60), 40,
                          900 + 200 * i, 36);
            }
        }
    }

    // Boss orbs vs the player.
    for (EnemyShot *o : world.all<EnemyShot>()) {
        if (!o->isDead() && o->hitbox().intersects(player.hitbox()) && !player.isInvulnerable()) {
            player.hurt();
            o->kill();
            burst(world, o->center(), QColor(230, 40, 70), 16, 420, 18);
        }
    }

    // Enemies vs the player, and enemies that got through.
    for (Enemy *e : enemies) {
        if (e->isDead())
            continue;
        if (e->hitbox().intersects(player.hitbox())) {
            if (!player.isInvulnerable()) {
                player.hurt();
                e->kill();
                burst(world, e->center(), enemyColor(e->kind()), 22, 520, 22);
            }
        } else if (e->pos().y() > Balance::kSceneHeight) {
            e->kill();
            if (m_mode.escapeCostsHealth)
                player.loseHealth();
            ++score.escaped;
        }
    }
    ev.playerHit = player.health() < healthBefore;
    return ev;
}
