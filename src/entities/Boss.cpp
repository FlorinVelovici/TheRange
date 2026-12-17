#include "entities/Boss.h"
#include <QtMath>
#include <algorithm>
#include <cmath>
#include "core/Balance.h"
#include "core/Frame.h"
#include "art/Art.h"
#include "systems/BossPatterns.h"

using namespace Balance;
namespace P = BossPatterns;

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
    const auto first = attacksFor(m_variant, 1);
    m_next = first.empty() ? Attack::None : first.front();
    if (!first.empty())
        m_attackTimer = 2.6;   // a moment to read it before the first attack
}

int Boss::phase() const
{
    if (m_hp * 3 > m_maxHp * 2)
        return 1;
    if (m_hp * 3 > m_maxHp)
        return 2;
    return 3;
}

std::vector<Boss::Attack> Boss::attacksFor(int variant, int phase)
{
    switch (variant) {
    case 2:  // the Warden
        return phase == 1 ? std::vector<Attack>{} : std::vector<Attack>{Attack::Ring};
    case 3:  // the Hive
        return phase == 3 ? std::vector<Attack>{Attack::DoubleSpiral, Attack::Spiral} : std::vector<Attack>{Attack::Spiral};
    case 4:  // Prism
        if (phase == 1)
            return {Attack::Wall};
        return phase == 2 ? std::vector<Attack>{Attack::Wall, Attack::Wall, Attack::Sweep}
                          : std::vector<Attack>{Attack::Sweep, Attack::Wall};
    case 6:  // Gemini
        if (phase == 1)
            return {Attack::Crossfire};
        if (phase == 2)
            return {Attack::Crossfire, Attack::Ring, Attack::Crossfire};
        return {Attack::Crossfire, Attack::Twins, Attack::Crossfire, Attack::Wall};
    case 5:  // Chroma
        if (phase == 1)
            return {Attack::Twins, Attack::Pair};
        if (phase == 2)
            return {Attack::Ring, Attack::Wall, Attack::Twins};
        return {Attack::Sweep, Attack::Ring, Attack::Wall, Attack::DoubleSpiral};
    default: // Nemesis
        return phase == 1 ? std::vector<Attack>{} : phase == 2 ? std::vector<Attack>{Attack::Pair}
                                                               : std::vector<Attack>{Attack::Fan};
    }
}

QString Boss::phaseText(int variant, int phase)
{
    switch (variant) {
    case 3:
        return phase == 2 ? "the brood splits: kill a splitter, then its young in the next colour"
                          : "two spirals turning both ways - find the arm of your colour";
    case 4:
        return phase == 2 ? "beams sweep across: be the colour it shows, it can't be dodged"
                          : "rage: beams and walls, faster";
    case 5:
        return phase == 2 ? "rings, walls and twin spirals - watch the colours under it"
                          : "rage: everything, faster";
    case 6:
        return phase == 2 ? "rings between the crossfire - and its pairs come faster"
                          : "rage: fans from both mouths, spirals and walls";
    default:
        return phase >= 3 ? "rage: faster, and more orbs at once"
                          : "it attacks now - watch the colours under it, and be that character";
    }
}

double Boss::attackInterval() const
{
    const int p = phase();
    switch (m_variant) {
    case 3: return p == 1 ? 3.2 : p == 2 ? 2.8 : 2.5;
    case 4: return p == 1 ? 4.0 : p == 2 ? 3.5 : 3.0;
    case 5: return p == 1 ? 2.3 : p == 2 ? 2.0 : 1.7;
    case 6: return p == 1 ? 2.3 : p == 2 ? 2.1 : 1.8;
    default: return p == 3 ? kBossAttackP3 : kBossAttackP2;
    }
}

QPointF Boss::mouth() const
{
    return m_center + QPointF(0, m_size.height() * 0.22);
}

QPointF Boss::mouthOf(int side) const
{
    return m_center + QPointF((side == 0 ? -1 : 1) * m_size.width() * 0.3, m_size.height() * 0.18);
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
    const int p = phase();
    const QPointF below(m_center.x(), m_center.y() + m_size.height() * 0.45);
    auto at = [&](int i, int count, double spacing) {
        const double dx = (i - (count - 1) / 2.0) * spacing;
        return QPointF(qBound(kSpawnMargin, below.x() + dx, kSceneWidth - kSpawnMargin), below.y());
    };
    auto add = [&](EnemyKind k, QPointF where, Trait t, ShipType c, ShipType second) {
        m_summons.push_back({k, where, m_rng.generateDouble(), t, c, second});
    };
    ++m_summonCount;
    const ShipType c = ShipType(m_rng.bounded(3));
    switch (m_variant) {
    case 3:   // the Hive: swarms, then splitters too
        if (p == 1 || m_summonCount % 2 == 0) {
            for (int i = 0; i < 4; ++i)
                add(EnemyKind::Small, at(i, 4, 100), Trait::Swarmer, p == 3 ? P::colorAt(int(c) + i / 2) : c, c);
        } else {
            add(EnemyKind::Medium, at(0, 1, 0), Trait::Splitter, c, c);
        }
        return;
    case 4:   // Prism: pairs, then armour
        if (p >= 2 && m_summonCount % 2 == 0) {
            add(EnemyKind::Medium, at(0, 1, 0), Trait::Armored, c, nextColor(c));
            return;
        }
        break;
    case 6: {   // Gemini: linked pairs; in phase 3 two of them, or a pair of shifters
        const int pairs = p == 3 && m_summonCount % 2 == 0 ? 2 : 1;
        for (int k = 0; k < pairs; ++k) {
            const int group = ++m_groups;
            const ShipType a = P::colorAt(int(c) + k), b = nextColor(a);
            const QPointF mid = at(k, pairs, 420);
            const double r = m_rng.generateDouble();
            for (int side : {-1, 1}) {
                const QPointF where(qBound(kSpawnMargin, mid.x() + side * kTwinSpacing / 2, kSceneWidth - kSpawnMargin),
                                    mid.y());
                m_summons.push_back({EnemyKind::Small, where, r, Trait::Twin, side < 0 ? a : b, side < 0 ? b : a, group});
            }
        }
        return;
    }
    case 5:   // Chroma: shifters, then swarms in phase 3
        if (p == 3 && m_summonCount % 2 == 0) {
            for (int i = 0; i < 4; ++i)
                add(EnemyKind::Small, at(i, 4, 100), Trait::Swarmer, c, c);
            return;
        }
        for (int i = 0; i < (p == 1 ? 2 : 3); ++i) {
            const ShipType ci = p == 1 ? c : P::colorAt(int(c) + i);
            add(EnemyKind::Medium, at(i, p == 1 ? 2 : 3, 150), Trait::Shifter, ci, nextColor(ci));
        }
        return;
    default:
        break;
    }
    // Phases 1-2: a pair of one colour, so the right character is obvious.
    // Phase 3: three mixed ones. The Warden mixes from phase 2 on.
    const bool mixed = p == 3 || (m_variant == 2 && p == 2);
    const int count = mixed ? 3 : 2;
    const EnemyKind same = nextKind();
    for (int i = 0; i < count; ++i) {
        const EnemyKind k = mixed ? nextKind() : same;
        const ShipType kc = k == EnemyKind::Small ? ShipType::Speeder : k == EnemyKind::Medium ? ShipType::Bomber
                                                                                              : ShipType::Destroyer;
        add(k, at(i, count, 150), Trait::Plain, kc, kc);
    }
}

std::vector<ShipType> Boss::upcomingColors() const
{
    int n = 0;
    switch (m_next) {
    case Attack::None:   return {};
    case Attack::Sweep:  n = 1; break;
    case Attack::Pair:
    case Attack::Twins:
    case Attack::Crossfire: n = 2; break;
    case Attack::Fan:
    case Attack::Ring:
    case Attack::Spiral:
    case Attack::DoubleSpiral:
    case Attack::Wall:   n = 3; break;
    }
    std::vector<ShipType> out;
    for (int i = 0; i < n; ++i)
        out.push_back(P::colorAt(m_volley + i));
    return out;
}

void Boss::startAttack(QPointF target)
{
    const QPointF from = mouth();
    QPointF d = target - from;
    const double len = qSqrt(d.x() * d.x() + d.y() * d.y());
    d = len > 0 ? d / len : QPointF(0, 1);
    const double speed = kBossOrbSpeed * m_mode.enemySpeed;
    const double aim = P::angleOf(d);
    auto add = [this](const std::vector<Shot> &shots) { m_shots.insert(m_shots.end(), shots.begin(), shots.end()); };
    m_streaming = m_next;
    m_streamTimer = 0;
    switch (m_next) {
    case Attack::None:
        break;
    case Attack::Pair:
        add(P::aimedPair(from, d, speed, m_volley));
        break;
    case Attack::Fan:
        add(P::fan(from, d, speed, m_volley, kBossFanAngle));
        break;
    case Attack::Ring:
        add(P::ring(from, aim, speed, phase() < 3 ? kWardenRing : kWardenRing + 4, kWardenGap, m_volley));
        if (phase() == 3 && m_variant == 2)   // and one straight at you, slower
            m_shots.push_back({from, d * speed * 0.8, P::colorAt(m_volley + 1)});
        break;
    case Attack::Wall:
        add(P::wall(from.y() + 40, kWallSpeed * m_mode.enemySpeed, m_volley, kWallSpacing, kWallGap));
        break;
    case Attack::Spiral:
        m_streamLeft = kSpiralTime;
        m_streamAngle = aim + M_PI / 3;   // the arms start beside you, not on you
        m_streamTurn = qDegreesToRadians(kSpiralTurn) * (m_rng.bounded(2) ? 1 : -1);
        break;
    case Attack::DoubleSpiral:
        m_streamLeft = kSpiralTime * 1.1;
        m_streamAngle = aim + M_PI / 3;
        m_streamTurn = qDegreesToRadians(kSpiralTurn);
        break;
    case Attack::Twins:
        m_streamLeft = kSpiralTime;
        m_streamAngle = M_PI / 2 - M_PI / 4;
        m_streamTurn = qDegreesToRadians(kSpiralTurn * 1.2);
        break;
    case Attack::Crossfire:
        // The left mouth now, the right one a moment later, in the other
        // colour: become the first, then the second.
        m_aim = target;
        m_crossSide = 0;
        m_streamLeft = kCrossfireDelay + 0.1;   // ends once both have fired
        m_streamTurn = 0;
        break;
    case Attack::Sweep: {
        // From one side to the other, across where you stand.
        const bool leftFirst = m_rng.bounded(2);
        m_streamLeft = kSweepTime;
        m_streamAngle = qDegreesToRadians(leftFirst ? 160.0 : 20.0);
        const double steps = kSweepTime / kSweepStep;
        m_streamTurn = qDegreesToRadians(leftFirst ? -140.0 : 140.0) / steps;
        break;
    }
    }
    if (m_streamLeft <= 0)
        m_streaming = Attack::None;
}

void Boss::stream(double dt)
{
    m_streamLeft -= dt;
    m_streamTimer -= dt;
    const double speed = m_mode.enemySpeed;
    while (m_streamTimer <= 0 && m_streamLeft > -1e-9) {
        const QPointF from = mouth();
        switch (m_streaming) {
        case Attack::Spiral: {
            const auto s = P::spiralStep(from, m_streamAngle, phase() >= 2 ? 4 : 3, kSpiralSpeed * speed, m_volley);
            m_shots.insert(m_shots.end(), s.begin(), s.end());
            m_streamTimer += kSpiralStep;
            break;
        }
        case Attack::DoubleSpiral: {
            const auto a = P::spiralStep(from, m_streamAngle, 3, kSpiralSpeed * speed, m_volley);
            const auto b = P::spiralStep(from, M_PI - m_streamAngle, 3, kSpiralSpeed * speed, m_volley);
            m_shots.insert(m_shots.end(), a.begin(), a.end());
            m_shots.insert(m_shots.end(), b.begin(), b.end());
            m_streamTimer += kSpiralStep * 1.6;
            break;
        }
        case Attack::Twins: {
            // Two emitters beside it, turning in mirror image.
            const QPointF left = from + QPointF(-kTwinOffset, 0);
            const auto a = P::spiralStep(left, m_streamAngle, 2, kSpiralSpeed * speed, m_volley);
            const auto b = P::mirrored(a, from.x());
            m_shots.insert(m_shots.end(), a.begin(), a.end());
            m_shots.insert(m_shots.end(), b.begin(), b.end());
            m_streamTimer += kSpiralStep * 1.2;
            break;
        }
        case Attack::Sweep:
            m_shots.push_back(P::beamStep(from, m_streamAngle, kSweepSpeed * speed, P::colorAt(m_volley)));
            m_streamTimer += kSweepStep;
            break;
        case Attack::Crossfire: {
            if (m_crossSide > 1) {
                m_streamLeft = 0;
                break;
            }
            // Phase 2 adds one beside it (a step aside isn't enough), phase 3 a fan.
            const auto s = P::crossfire(mouthOf(m_crossSide), m_aim, kCrossfireSpeed * speed,
                                        P::colorAt(m_volley + m_crossSide), phase(), kBossFanAngle);
            m_shots.insert(m_shots.end(), s.begin(), s.end());
            ++m_crossSide;
            m_streamTimer += kCrossfireDelay;
            break;
        }
        default:
            m_streamLeft = 0;
            break;
        }
        m_streamAngle += m_streamTurn;
    }
    if (m_streamLeft <= 0) {
        m_streaming = Attack::None;
        m_recover = kBossRecover;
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
        const double variantSpeed = m_variant == 2 ? 1.15 : m_variant == 3 ? 0.8 : m_variant == 5 ? 1.1 : 1.0;
        const double speed = kBossSweepSpeed * (p == 3 ? kBossRageSpeed : 1.0) * variantSpeed;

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
        // moment after attacking (the opening to hit it); keeps drifting,
        // slower, while a spiral or a beam comes out.
        m_recover = qMax(0.0, m_recover - dt);
        const double target = windingUp() || recovering() ? 0.0 : streaming() ? m_dir * speed * 0.6 : m_dir * speed;
        m_vx += (target - m_vx) * qMin(1.0, (target == 0 ? 8.0 : 3.0) * dt);
        m_center.rx() += m_vx * dt;

        m_summonTimer -= dt;
        if (m_summonTimer <= 0) {
            if (m_minions < kBossMaxMinions)
                summon();
            m_summonTimer = (p == 3 ? kBossSummonP3 : kBossSummonP1) * m_mode.spawnInterval
                            * (m_variant == 3 ? 1.3 : 1.0);   // the Hive's swarms are bigger
        }

        const auto attacks = attacksFor(m_variant, p);
        if (streaming()) {
            stream(dt);
        } else if (m_windup > 0) {
            m_windup -= dt;
            if (m_windup <= 0) {
                startAttack(frame.playerCenter);
                if (!streaming())
                    m_recover = kBossRecover;
            }
        } else if (!attacks.empty()) {
            m_attackTimer -= dt;
            if (m_attackTimer <= 0) {
                // The colours are chosen now and shown during the wind-up.
                m_next = attacks[size_t(m_attackIndex++) % attacks.size()];
                m_volley = int(m_rng.bounded(3));
                m_windup = kBossWindup;
                m_windupStarted = true;
                m_attackTimer = attackInterval();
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
