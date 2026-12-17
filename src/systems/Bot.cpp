#include "systems/Bot.h"
#include <QtMath>
#include <limits>
#include "core/Balance.h"
#include "core/Input.h"
#include "systems/Rules.h"

void Bot::hold(Input &input, int key, bool on)
{
    if (on)
        input.keyDown(key);
    else
        input.keyUp(key);
}

void Bot::drive(Input &input, const Seen &s, double dt)
{
    const double reaction = 0.02 + (1.0 - m_skill) * 0.35;   // seconds between decisions
    m_switchCooldown -= dt;
    m_think -= dt;

    // Boss speed estimate, to lead the nuke.
    if (s.boss) {
        if (dt > 0 && !m_lastBoss.isNull())
            m_bossVx = 0.8 * m_bossVx + 0.2 * (s.boss->x() - m_lastBoss.x()) / dt;
        m_lastBoss = *s.boss;
    }

    if (m_think <= 0) {
        m_think = reaction;

        // 2. Target: the enemy closest to getting through (not one already
        // level with the player: too late to shoot it).
        m_targetIndex = -1;
        int current = -1;
        double best = -std::numeric_limits<double>::max();
        for (int i = 0; i < int(s.enemies.size()); ++i) {
            const auto &e = s.enemies[i];
            if (e.at.y() < 0 || e.at.y() > s.player.y() - 160)
                continue;
            // Not yet: it is shielded, or the gun for it is too hot. One whose
            // colour is unknown (darkness) is walked under to see it.
            if (e.shielded || (e.color >= 0 && s.overheated[e.color]))
                continue;
            if (e.id == m_targetId)
                current = i;
            const double score = e.at.y() - 0.3 * qAbs(e.at.x() - s.player.x()) + (e.urgent ? 900 : 0);
            if (score > best) {
                best = score;
                m_targetIndex = i;
            }
        }
        // Stick to the current target unless another is much more urgent.
        if (current >= 0 && m_targetIndex >= 0 && current != m_targetIndex && !s.enemies[m_targetIndex].urgent
            && s.enemies[m_targetIndex].at.y() < s.enemies[current].at.y() + 220)
            m_targetIndex = current;
        if (m_targetIndex >= 0) {
            const auto &e = s.enemies[m_targetIndex];
            // A human sometimes picks the wrong character for a new target.
            if (e.color < 0) {
                m_targetId = 0;   // decide once its colour shows
                m_wantShip.reset();
            } else if (e.id != m_targetId) {
                m_targetId = e.id;
                m_targetKind = e.kind;
                m_wantShip = ShipType(e.color);
                m_wrongTimer = 0;
                if (m_rng.generateDouble() > m_skill * 1.05) {
                    m_wantShip = ShipType((int(*m_wantShip) + 1) % kShipTypeCount);
                    m_wrongTimer = 0.25 + (1.0 - m_skill) * 0.6;   // until the ricochet is noticed
                }
            } else if (m_wrongTimer > 0 && (m_wrongTimer -= reaction) <= 0) {
                m_wantShip = ShipType(e.color);
            } else if (m_wrongTimer <= 0) {
                m_wantShip = ShipType(e.color);   // it may have changed colour (shifter, broken shell)
            }
            // Lead the shot a little.
            const double t = qMax(0.0, (s.player.y() - e.at.y()) / 1000.0);
            m_target = e.at + e.velocity * t;
        } else {
            m_wantShip.reset();
        }
        // With a nuke ready, the boss is the target, unless a minion is
        // about to get through.
        if (s.boss && s.nukes > 0
            && (m_targetIndex < 0 || s.enemies[m_targetIndex].at.y() < Balance::kPlayerAreaTop + 30)) {
            const double t = (s.player.y() - s.boss->y()) / Balance::kNukeSpeed;
            m_target = QPointF(s.boss->x() + m_bossVx * t, s.boss->y());
            m_targetIndex = -2;   // boss mode
        }

        // Danger of standing at x, for things on a collision course in the
        // next moments (moving there takes time, so it is simulated).
        auto canStand = [&](const Seen::Thing &e) {
            return e.color == int(s.ship) && !e.shielded && qAbs(e.at.x() - s.player.x()) < 40
                   && s.player.y() - e.at.y() > 260;
        };
        const double horizon = 0.5 + 0.4 * m_skill;
        auto danger = [&](double x) {
            double d = 0;
            const double dist = x - s.player.x();
            auto check = [&](const Seen::Thing &t) {
                for (double ahead = 0; ahead <= horizon; ahead += 0.05) {
                    const double moved = qMin(s.playerSpeed * ahead, qAbs(dist));
                    const double px = s.player.x() + (dist > 0 ? moved : -moved);
                    const QPointF q = t.at + t.velocity * ahead;
                    if (qAbs(q.x() - px) < t.radius + s.playerRadius + 12
                        && qAbs(q.y() - s.player.y()) < t.radius + s.playerRadius + 20) {
                        d += 1.0 - ahead / horizon * 0.5;
                        return;
                    }
                }
            };
            for (const auto &o : s.orbs)
                if (o.color != int(s.ship))   // its own colour is absorbed
                    check(o);
            for (const auto &e : s.enemies)
                if (!canStand(e))
                    check(e);
            return d;
        };
        const bool aiming = m_targetIndex >= 0 || m_targetIndex == -2;
        const double want = aiming ? m_target.x() : s.player.x();
        double bestX = s.player.x(), bestScore = -1e18;
        for (double x = s.player.x() - 480; x <= s.player.x() + 480; x += 40) {
            if (x < 70 || x > Balance::kSceneWidth - 70)
                continue;
            const double score = -danger(x) * 5000 - qAbs(x - want);
            if (score > bestScore) {
                bestScore = score;
                bestX = x;
            }
        }
        m_goalX = qAbs(bestX - want) < 40 ? want : bestX;

        // Orbs it can't get away from (a wall, a beam, a ring): become the
        // colour of the first one that would hit, and soak it.
        m_absorb.reset();
        if (danger(bestX) > 0.4 * m_skill) {
            double soonest = 1e9;
            for (const auto &o : s.orbs) {
                if (o.color < 0 || o.color == int(s.ship))
                    continue;
                const QPointF d = s.player - o.at;
                const double along = QPointF::dotProduct(d, o.velocity);
                if (along <= 0)
                    continue;   // moving away
                const double t = along / qMax(1.0, QPointF::dotProduct(o.velocity, o.velocity));
                const QPointF miss = o.at + o.velocity * t - s.player;
                if (qAbs(miss.x()) < o.radius + s.playerRadius + 20 && t < soonest && t < 0.9) {
                    soonest = t;
                    m_absorb = ShipType(o.color);
                }
            }
        }
    }

    // Movement: go to the safest spot near the target.
    const double dx = m_goalX - s.player.x();
    const double dir = qAbs(dx) > 14 ? (dx > 0 ? 1 : -1) : 0;
    hold(input, input.primaryKey(Action::Right), dir > 0);
    hold(input, input.primaryKey(Action::Left), dir < 0);
    // Stay low: the most time to react.
    hold(input, input.primaryKey(Action::Down), s.player.y() < Balance::kSceneHeight - 160);
    hold(input, input.primaryKey(Action::Up), false);

    // Switch character (one tap at a time).
    if (m_switchHeld) {
        hold(input, input.primaryKey(Action::SwitchShip), false);
        m_switchHeld = false;
    } else if (m_absorb && *m_absorb != s.ship && m_switchCooldown <= 0) {
        hold(input, input.primaryKey(Action::SwitchShip), true);   // soak the orb coming
        m_switchHeld = true;
        m_switchCooldown = 0.05 + (1.0 - m_skill) * 0.2;
    } else if (!m_absorb && m_wantShip && *m_wantShip != s.ship && m_switchCooldown <= 0 && m_targetIndex >= 0) {
        hold(input, input.primaryKey(Action::SwitchShip), true);
        m_switchHeld = true;
        m_switchCooldown = 0.05 + (1.0 - m_skill) * 0.2;
    }

    // Fire when lined up with the right character.
    bool fire = false;
    if (m_targetIndex >= 0 && m_targetIndex < int(s.enemies.size()) && m_wantShip)
        fire = s.ship == *m_wantShip && qAbs(m_target.x() - s.player.x()) < 45;
    hold(input, input.primaryKey(Action::Fire), fire);

    // Nuke when lined up under the boss.
    if (m_nukeHeld) {
        hold(input, input.primaryKey(Action::Nuke), false);
        m_nukeHeld = false;
    } else if (m_targetIndex == -2 && s.nukes > 0 && qAbs(m_target.x() - s.player.x()) < 40
               && (qAbs(m_bossVx) < 120 || m_skill < 0.9 || s.nukes > 1)) {
        hold(input, input.primaryKey(Action::Nuke), true);
        m_nukeHeld = true;
    }
}
