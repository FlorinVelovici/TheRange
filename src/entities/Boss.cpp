#include "entities/Boss.h"
#include <QtMath>
#include <algorithm>
#include <cmath>
#include "core/Balance.h"
#include "core/Frame.h"
#include "art/Art.h"

using namespace Balance;

Boss::Boss(int hp, const DifficultySettings &mode, quint32 seed, double startX, int variant, const QString &sprite)
    : m_mode(mode), m_variant(variant), m_sprite(sprite), m_rng(seed), m_hp(hp), m_maxHp(hp)
{
    const auto stats = enemy(EnemyKind::Boss);
    setSprite(m_sprite, stats.size);
    m_center = {startX, -m_size.height() / 2};
    m_baseY = m_center.y();
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);
    std::shuffle(std::begin(m_order), std::end(m_order), m_rng);
    m_leg = kBossLegMin + m_rng.generateDouble() * (kBossLegMax - kBossLegMin);
}

int Boss::phase() const
{
    if (m_hp * 3 > m_maxHp * 2)
        return 1;
    if (m_hp * 3 > m_maxHp)
        return 2;
    return 3;
}

QPointF Boss::mouth() const
{
    return m_center + QPointF(0, m_size.height() * 0.22);
}

double Boss::descent01() const
{
    if (m_entering)
        return 0;
    return qBound(0.0, (m_baseY - kBossStartY) / (kBossLimitY - kBossStartY), 1.0);
}

void Boss::hit()
{
    if (m_hp <= 0)
        return;
    --m_hp;
    m_flash = 0.25;
    if (m_hp == 0)
        kill();
}

void Boss::push(double fraction)
{
    if (!m_entering)
        m_baseY = qMin(kBossLimitY, m_baseY + fraction * (kBossLimitY - kBossStartY));
}

EnemyKind Boss::nextKind()
{
    const EnemyKind k = m_order[m_kindIndex];
    m_kindIndex = (m_kindIndex + 1) % 3;
    if (m_kindIndex == 0)
        std::shuffle(std::begin(m_order), std::end(m_order), m_rng);
    return k;
}

void Boss::summon()
{
    // Phases 1-2: a pair of one colour, so the right character is obvious.
    // Phase 3: three mixed ones.
    const int p = phase();
    // The Warden mixes from phase 2 on.
    const bool mixed = p == 3 || (m_variant == 2 && p == 2);
    const int count = mixed ? 3 : 2;
    const EnemyKind same = nextKind();
    for (int i = 0; i < count; ++i) {
        const EnemyKind k = mixed ? nextKind() : same;
        const double dx = (i - (count - 1) / 2.0) * 150;
        const double x = qBound(kSpawnMargin, m_center.x() + dx, kSceneWidth - kSpawnMargin);
        m_summons.push_back({k, {x, m_center.y() + m_size.height() * 0.45}, m_rng.generateDouble()});
    }
}

std::vector<ShipType> Boss::upcomingColors() const
{
    const int n = m_variant == 2 || phase() == 3 ? 3 : 2;
    std::vector<ShipType> out;
    for (int i = 0; i < n; ++i)
        out.push_back(ShipType((m_volley + i) % 3));
    return out;
}

void Boss::fire(QPointF target)
{
    const QPointF from = mouth();
    QPointF d = target - from;
    const double len = qSqrt(d.x() * d.x() + d.y() * d.y());
    d = len > 0 ? d / len : QPointF(0, 1);
    const double speed = kBossOrbSpeed * m_mode.enemySpeed;
    // Orbs wear a character's colour: be that character and they are absorbed.
    const auto colorAt = [](int i) { return ShipType(((i % 3) + 3) % 3); };
    const int volley = m_volley;   // chosen when the windup started (shown then)
    if (m_variant == 2) {
        // A ring of orbs with a gap aimed at you: dodge into the gap, or turn
        // into the colour of the arc coming at you. Three arcs, one per colour.
        const int count = phase() < 3 ? kWardenRing : kWardenRing + 4;
        const double aim = qAtan2(d.y(), d.x());
        for (int i = 0; i < count; ++i) {
            const double a = aim + M_PI * 2 * (i + 0.5) / count;
            if (qAbs(std::remainder(a - aim, 2 * M_PI)) < qDegreesToRadians(kWardenGap))
                continue;
            m_shots.push_back({from, QPointF(qCos(a), qSin(a)) * speed, colorAt(volley + i * 3 / count)});
        }
        if (phase() == 3)   // and one straight at you, slower
            m_shots.push_back({from, d * speed * 0.8, colorAt(volley + 1)});
        return;
    }
    if (phase() < 3) {
        // Phase 2: two orbs side by side in different colours - absorb one,
        // so stand on the right side as the right character.
        const double base = qAtan2(d.y(), d.x());
        for (int i = 0; i < 2; ++i) {
            const double a = base + qDegreesToRadians(kBossFanAngle * (i - 0.5) * 0.6);
            m_shots.push_back({from, QPointF(qCos(a), qSin(a)) * speed, colorAt(volley + i)});
        }
        return;
    }
    // Phase 3: a fan of three, one of each colour - only one can be absorbed.
    const double base = qAtan2(d.y(), d.x());
    for (int i = -1; i <= 1; ++i) {
        const double a = base + qDegreesToRadians(kBossFanAngle * i);
        m_shots.push_back({from, QPointF(qCos(a), qSin(a)) * speed, colorAt(volley + i + 1)});
    }
}

void Boss::update(double dt, const Frame &frame)
{
    m_t += dt;
    m_windupStarted = false;
    m_flash = qMax(0.0, m_flash - dt);

    if (m_entering) {
        m_baseY += kBossEnterSpeed * dt;
        if (m_baseY >= kBossStartY) {
            m_baseY = kBossStartY;
            m_entering = false;
        }
    } else {
        // Sinks slowly: the timer of the fight.
        m_baseY += (kBossLimitY - kBossStartY) / m_mode.bossDescentTime * dt;
        m_baseY = qMin(m_baseY, kBossLimitY);

        const int p = phase();
        const double speed = kBossSweepSpeed * (p == 3 ? kBossRageSpeed : 1.0) * (m_variant == 2 ? 1.15 : 1.0);

        // Smooth zig-zag: turn after a random leg or at the margins.
        m_leg -= dt;
        if (m_leg <= 0) {
            m_dir = -m_dir;
            m_leg = kBossLegMin + m_rng.generateDouble() * (kBossLegMax - kBossLegMin);
        }
        if (m_center.x() < kBossMargin)
            m_dir = 1;
        else if (m_center.x() > kSceneWidth - kBossMargin)
            m_dir = -1;
        // Stands still while winding up (the glow is easy to read) and for a
        // moment after attacking (the opening to hit it).
        m_recover = qMax(0.0, m_recover - dt);
        const double target = windingUp() || recovering() ? 0.0 : m_dir * speed;
        m_vx += (target - m_vx) * qMin(1.0, (target == 0 ? 8.0 : 3.0) * dt);
        m_center.rx() += m_vx * dt;

        m_summonTimer -= dt;
        if (m_summonTimer <= 0) {
            if (m_minions < kBossMaxMinions)
                summon();
            m_summonTimer = (p == 3 ? kBossSummonP3 : kBossSummonP1) * m_mode.spawnInterval;
        }

        if (p >= 2) {
            if (m_windup > 0) {
                m_windup -= dt;
                if (m_windup <= 0) {
                    fire(frame.playerCenter);
                    m_recover = kBossRecover;
                }
            } else {
                m_attackTimer -= dt;
                if (m_attackTimer <= 0) {
                    m_windup = kBossWindup;
                    m_windupStarted = true;
                    m_volley = int(m_rng.bounded(3));
                    m_attackTimer = p == 3 ? kBossAttackP3 : kBossAttackP2;
                }
            }
        }
    }

    m_center.setY(m_baseY + 14 * qSin(m_t * 2.2));   // a gentle hover
    m_pos = m_center - QPointF(m_size.width() / 2, m_size.height() / 2);

    // Pose pivots at the bottom centre: lift by half the growth to stay centred.
    double s = 1.0 + 0.12 * (m_flash / 0.25);
    if (windingUp())
        s += 0.05 * (1 + qSin(m_t * 40));
    m_pose.scaleX = m_pose.scaleY = s;
    m_pose.offsetY = m_size.height() * (s - 1) / 2;
    m_pose.rotation = -m_vx / kBossSweepSpeed * 6.0;
    const bool white = m_flash > 0.12;
    if (white != m_white) {
        m_white = white;
        const auto stats = enemy(EnemyKind::Boss);
        if (white)
            setSprite(Art::whiteOf(Art::get(m_sprite).pixmap), stats.size);
        else
            setSprite(m_sprite, stats.size);
    }
}
