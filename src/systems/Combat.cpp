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
QColor enemyColor(const Enemy *e)
{
    return e->kind() == EnemyKind::Boss && e->trait() == Trait::Plain ? QColor(230, 40, 70) : shipColor(e->color());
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

void Combat::ring(World &world, QPointF at, const QColor &color, double size, double endScale, double lifetime)
{
    Particle::Spec spec;
    spec.color = color;
    spec.size = size;
    spec.endScale = endScale;
    spec.lifetime = lifetime;
    spec.drag = 0;
    spec.ring = true;
    world.add(std::make_unique<Particle>(at, QPointF(), spec), 12);
}

CombatEvents Combat::resolve(World &world, Player &player, Score &score)
{
    CombatEvents ev;
    const auto enemies = world.all<Enemy>();
    const auto bosses = world.all<Boss>();
    Boss *boss = bosses.empty() ? nullptr : bosses.front();
    const int healthBefore = player.health();

    // A kill: sparks, score (with the combo) and the colour chain.
    auto killed = [&](Enemy *e, ShipType killedColor) {
        const QColor c = shipColor(killedColor);
        const double big = e->kind() == EnemyKind::Big ? 1.5 : e->kind() == EnemyKind::Medium ? 1.2 : 1.0;
        burst(world, e->center(), c, int(22 * big), 520 * big, 22);
        ring(world, e->center(), c, 60 * big, 4.0, 0.3);
        score.combo.kill();
        if (e->trait() == Trait::Splitter)
            ev.splits.push_back({e->center(), e->splitColor()});
        const int pts = qRound(e->score() * m_mode.scoreMultiplier * score.combo.multiplier());
        score.points += pts;
        ++score.kills;
        ++ev.kills;
        ev.bigKills += e->kind() == EnemyKind::Big;
        const int m = score.combo.multiplier();
        ev.popups.push_back({e->center(), m > 1 ? QString("+%1 x%2").arg(pts).arg(m) : QString("+%1").arg(pts),
                             c.lighter(130)});
        if (const int bonus = score.chain.kill(killedColor)) {
            const int chainPts = qRound(bonus * m_mode.scoreMultiplier * m_chainFactor);
            score.points += chainPts;
            ++ev.chains;
            ev.popups.push_back({e->center() + QPointF(0, -70),
                                 QString("CHAIN %1  +%2").arg(score.chain.level()).arg(chainPts),
                                 QColor(255, 230, 120)});
            ring(world, e->center(), QColor(255, 230, 120), 110, 3.2, 0.4);
        }
    };
    auto partnerOf = [&](const Enemy *e) -> Enemy * {
        if (e->partner() == 0)
            return nullptr;
        for (Enemy *o : enemies)
            if (o->serial() == e->partner() && !o->isDead())
                return o;
        return nullptr;
    };

    // Projectiles vs enemies.
    for (Projectile *p : world.all<Projectile>()) {
        if (p->isInert())
            continue;
        for (Enemy *e : enemies) {
            if (e->isDead() || e->isDormant() || e == p->lastHit() || !p->hitbox().intersects(e->hitbox()))
                continue;   // shots pass through a dormant twin
            if (e->canBeHurtBy(p->from())) {
                if (p->pierce() > 0)
                    p->pierced(e);
                else
                    p->kill();
                const ShipType killedColor = e->color();
                // A linked pair: the first one only falls dormant; the other
                // one, killed in time, takes both down.
                Enemy *partner = partnerOf(e);
                if (partner && !partner->isDormant() && e->hp() <= 1) {
                    e->fallDormant(Balance::kTwinWindow);
                    burst(world, e->center(), shipColor(killedColor), 14, 380, 16);
                    ring(world, partner->center(), shipColor(partner->color()), 90, 2.4, 0.35);
                    ev.popups.push_back({partner->center() + QPointF(0, -70),
                                         QString("NOW %1!").arg(QString(shipName(partner->color())).toUpper()),
                                         shipColor(partner->color()).lighter(130)});
                    ++ev.twinsDown;
                    ++ev.hits;
                    break;
                }
                const Enemy::Hit hit = e->damage(1);
                if (hit.shellBroken) {   // the core shows: another colour now
                    ring(world, e->center(), shipColor(killedColor), 120, 2.6, 0.35);
                    burst(world, e->center(), shipColor(killedColor), 16, 420, 18);
                    ev.popups.push_back({e->center() + QPointF(0, -60), QString("SHELL BROKEN"),
                                         shipColor(e->color()).lighter(130)});
                    ++ev.shellsBroken;
                }
                if (e->isDead()) {
                    killed(e, killedColor);
                    if (partner && partner->isDormant()) {   // the pair, in time
                        partner->kill();
                        killed(partner, partner->color());
                        const int pairPts = qRound(Balance::kTwinPairBonus * m_mode.scoreMultiplier);
                        score.points += pairPts;
                        ++ev.pairs;
                        ev.popups.push_back({(e->center() + partner->center()) / 2 + QPointF(0, -110),
                                             QString("PAIR  +%1").arg(pairPts), QColor(255, 240, 200)});
                        ring(world, (e->center() + partner->center()) / 2, QColor(255, 240, 200), 140, 3.6, 0.45);
                    }
                } else {
                    burst(world, p->center(), shipColor(p->from()), 6, 260, 14);
                    ++ev.hits;
                }
            } else {
                // Wrong character: the shot bounces off and does nothing.
                p->ricochet(m_rng.generateDouble());
                burst(world, p->center(), QColor(230, 230, 240), 5, 300, 10);
                ++score.ricochets;
                ++ev.ricochets;
                ev.wrongShots.push_back({e->center(), e->shielded() ? e->guardColor() : e->color(), e->shielded()});
                if (!m_forgiving)
                    score.combo.reset();   // wrong character: the combo is gone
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
                ++ev.orbsDestroyed;
            }
        }
        if (boss && !boss->isDead() && !boss->entering() && n->hitbox().intersects(boss->hitbox())) {
            n->kill();
            boss->hit();
            ++ev.nukeHits;
            ++score.nukeHits;
            burst(world, n->center(), QColor(255, 160, 60), 40, 700, 30);
            ring(world, n->center(), QColor(255, 200, 90), 120, 5.0, 0.45);
            ev.popups.push_back({n->center() + QPointF(0, -60), QString("-1"), QColor(255, 220, 90)});
            score.points += qRound(50 * m_mode.scoreMultiplier);
            if (boss->isDead()) {
                ev.bossKilled = true;
                score.points += qRound(Balance::enemy(EnemyKind::Boss).score * m_mode.scoreMultiplier);
                ring(world, boss->center(), QColor(255, 240, 200), 200, 9.0, 0.8);
                ring(world, boss->center(), QColor(230, 40, 70), 160, 6.0, 0.6);
                for (int i = 0; i < 4; ++i)
                    burst(world, boss->center(), i % 2 ? QColor(230, 40, 70) : QColor(255, 220, 60), 40,
                          900 + 200 * i, 36);
            }
        }
    }

    // Boss orbs vs the player: your own colour is absorbed.
    for (EnemyShot *o : world.all<EnemyShot>()) {
        if (o->isDead() || !o->hitbox().intersects(player.hitbox()))
            continue;
        if (o->color() == player.ship()) {
            o->kill();
            ++ev.absorbed;
            ++score.absorbed;
            score.points += qRound(Balance::kAbsorbScore * m_mode.scoreMultiplier);
            ring(world, player.center(), shipColor(o->color()), 90, 2.2, 0.3);
            burst(world, o->center(), shipColor(o->color()).lighter(130), 8, 220, 10);
            continue;
        }
        if (!player.isInvulnerable()) {
            player.hurt();
            ++score.hurtByOrbs;
            o->kill();
            burst(world, o->center(), QColor(230, 40, 70), 16, 420, 18);
        }
    }

    // Enemies vs the player, and enemies that got through.
    for (Enemy *e : enemies) {
        if (e->isDead())
            continue;
        if (e->isDormant()) {   // harmless while dormant; gone if it leaves the screen
            if (e->pos().y() > Balance::kSceneHeight)
                e->kill();
            continue;
        }
        if (e->hitbox().intersects(player.hitbox())) {
            if (!player.isInvulnerable()) {
                player.hurt();
                ++score.hurtByEnemies;
                e->kill();
                burst(world, e->center(), enemyColor(e), 22, 520, 22);
            }
        } else if (e->pos().y() > Balance::kSceneHeight) {
            e->kill();
            if (!e->movement().isAttacking()) {   // a dodged dive is the player's win
                if (m_mode.escapeCostsHealth && m_escapesHurt)
                    player.loseHealth();
                ++score.escaped;
                ++ev.escaped;
                ev.escapedAt.push_back(e->center());
                score.combo.reset();   // letting one through ends the combo
            }
        }
    }
    ev.playerHit = player.health() < healthBefore;
    if (ev.playerHit)
        score.combo.reset();
    return ev;
}
