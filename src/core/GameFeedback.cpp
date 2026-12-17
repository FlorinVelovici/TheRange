#include "core/Game.h"
#include "fx/Darkness.h"
#include <QApplication>
#include <algorithm>
#include <QFont>
#include <QGraphicsRectItem>
#include <QLinearGradient>
#include <QGraphicsSimpleTextItem>
#include <QtMath>
#include <QKeyEvent>
#include <QPainterPath>
#include "art/Art.h"
#include "core/Balance.h"
#include "core/Frame.h"
#include "systems/Rules.h"
#include "entities/Boss.h"
#include "entities/Enemy.h"
#include "entities/EnemyShot.h"
#include "entities/Nuke.h"
#include "fx/FloatingText.h"
#include "fx/Sound.h"
#include "fx/Particle.h"
#include "entities/Player.h"
#include "entities/Projectile.h"
#include "entities/PowerUp.h"
#include <QGraphicsEllipseItem>
#include "fx/Dust.h"
#include "ui/Hud.h"
#include "ui/Overlay.h"
#include <QMouseEvent>
#include <QStringList>
#include <QRandomGenerator>
#include <QSettings>
#include "fx/Haptics.h"

// Game: what the player sees and hears react to what happened (effects,
// power-ups, HUD, banners, screen shake).

void Game::react(const CombatEvents &ev)
{
    if (ev.bigKills > 0)
        Sound::play(Sfx::BigExplode);
    else if (ev.kills > 0)
        Sound::play(Sfx::Explode);
    if (ev.hits > 0)
        Sound::play(Sfx::Hit);
    if (ev.ricochets > 0)
        Sound::play(Sfx::Ricochet);
    if (ev.playerHit)
        Sound::play(Sfx::Hurt);
    if (ev.absorbed > 0)
        Sound::play(Sfx::Absorb);
    if (ev.chains > 0 || ev.pairs > 0)
        Sound::play(Sfx::Combo);
    if (ev.nukeHits > 0 && !ev.bossKilled)
        Sound::play(Sfx::NukeImpact);
    if (ev.bossKilled)
        Sound::play(Sfx::BossDeath);
    // Phones buzz for what matters most (only one buzz a frame).
    if (!m_bot) {
        if (ev.bossKilled)
            Haptics::pattern(90, 70, 200);
        else if (ev.playerHit)
            Haptics::buzz(70);
        else if (ev.nukeHits > 0)
            Haptics::buzz(45);
        else if (ev.escaped > 0)
            Haptics::buzz(35);
        else if (ev.bigKills > 0)
            Haptics::buzz(12);
    }
    const int mult = m_score.combo.multiplier();
    if (mult > m_lastMultiplier)
        Sound::play(Sfx::Combo);
    m_lastMultiplier = mult;
    if (m_boss && ev.escaped > 0 && settingsFor(m_difficulty).escapeCostsHealth)
        m_boss->push(Balance::kBossEscapePush * ev.escaped);
    const bool shieldBroke = m_player->takeShieldBreak();
    if (shieldBroke) {
        m_combat->ring(m_world, m_player->center(), PowerUps::color(PowerKind::Shield), 140, 2.6, 0.35);
        m_world.add(std::make_unique<FloatingText>(m_player->center() - QPointF(0, 90), QString("BLOCKED"),
                                                   PowerUps::color(PowerKind::Shield), 40), 13);
        Sound::play(Sfx::Ricochet);
    }
    // An enemy got through: make it impossible to miss.
    std::vector<double> marked;   // a swarm gets through together: one label for those close by
    for (const QPointF &at : ev.escapedAt) {
        const QPointF where(qBound(80.0, at.x(), Balance::kSceneWidth - 80), Balance::kSceneHeight - 60);
        if (std::any_of(marked.begin(), marked.end(), [&](double x) { return qAbs(x - where.x()) < 320; }))
            continue;
        marked.push_back(where.x());
        m_world.add(std::make_unique<FloatingText>(where, m_boss ? QString("BOSS CLOSER") : QString("-1"),
                                                   QColor(255, 70, 80), 44), 13);
    }
    if (ev.escaped > 0) {
        m_escapeFlash = 0.45;
        m_shake = qMax(m_shake, 9.0);
        Sound::play(Sfx::Hurt);
    }
    for (const auto &p : ev.popups)
        m_world.add(std::make_unique<FloatingText>(p.at, p.text, p.color), 13);
    if (m_tutorial.active()) {
        for (int i = 0; i < ev.kills; ++i)
            m_tutorial.kill();
        m_killsOffset += ev.kills;
    }
    // Wrong character: say which one would have worked, right where it happened.
    m_shieldPopupCooldown = qMax(0.0, m_shieldPopupCooldown - 1.0 / 60);
    if (!ev.wrongShots.empty() && ev.wrongShots.front().shielded) {
        // An escort: no use switching, its generator has to go first.
        const auto &w = ev.wrongShots.front();
        if (m_shieldPopupCooldown <= 0) {
            m_shieldPopupCooldown = 0.9;
            m_world.add(std::make_unique<FloatingText>(w.at - QPointF(0, 40), QString("SHIELDED: hit its pylon"),
                                                       shipColor(w.needed), 36), 13);
        }
    } else if (!ev.wrongShots.empty()) {
        const auto &w = ev.wrongShots.front();
        m_hintShip = w.needed;
        m_hintTime = Balance::kWrongHintTime;
        if (m_wrongPopupCooldown <= 0) {
            m_wrongPopupCooldown = 0.7;
            m_world.add(std::make_unique<FloatingText>(w.at - QPointF(0, 40),
                                                       QString("%1 [%2]").arg(QString(shipName(w.needed)).toUpper())
                                                           .arg(int(w.needed) + 1),
                                                       shipColor(w.needed), 40), 13);
        }
    }
    if (ev.bigKills > 0)
        m_shake = qMax(m_shake, 5.0);
    if (ev.nukeHits > 0) {
        m_shake = qMax(m_shake, 22.0);
        m_flash = 0.3;
        m_hitStop = 0.09;
    }
    if (ev.playerHit) {
        m_shake = qMax(m_shake, 12.0);
        m_hitStop = qMax(m_hitStop, 0.06);
    }
    if (ev.bossKilled) {
        m_shake = 40;
        m_flash = 0.6;
        m_hitStop = 0.25;
        // The boss takes everything it brought with it.
        for (Enemy *e : m_world.all<Enemy>()) {
            m_combat->burst(m_world, e->center(), QColor(255, 220, 60), 16, 500, 18);
            e->kill();
        }
        for (EnemyShot *o : m_world.all<EnemyShot>())
            o->kill();
        endRun(true);
    }
}

void Game::dropPowerUp(const CombatEvents &ev)
{
    const int chain = m_score.combo.chain();
    if (PowerUps::dropsAt(m_lastChain, chain) && !ev.popups.empty()) {
        const bool fight = m_fight->stage() == BossFight::Stage::Fight;
        const PowerKind k = PowerUps::pick(m_powerRng, fight, m_player->health(), m_player->maxHealth());
        QPointF at = ev.popups.back().at;
        at.setY(qMin(at.y(), Balance::kPlayerAreaTop - 100.0));
        m_world.add(std::make_unique<PowerUp>(k, at), 12);
        m_combat->ring(m_world, at, PowerUps::color(k), 90, 2.5, 0.35);
    }
    m_lastChain = chain;
}

void Game::collectPowerUps()
{
    for (PowerUp *u : m_world.all<PowerUp>()) {
        if (!u->hitbox().intersects(m_player->hitbox()))
            continue;
        const PowerKind k = u->kind();
        switch (k) {
        case PowerKind::Shield: m_player->giveShield(PowerUps::kShieldTime); break;
        case PowerKind::Rapid:  m_player->giveRapid(PowerUps::kRapidTime); break;
        case PowerKind::Heal:   m_player->heal(); break;
        case PowerKind::Nuke:   m_fight->grantNuke(); break;
        }
        u->kill();
        m_combat->ring(m_world, m_player->center(), PowerUps::color(k), 120, 2.4, 0.3);
        m_world.add(std::make_unique<FloatingText>(m_player->center() - QPointF(0, 110),
                                                   QString(PowerUps::name(k)), PowerUps::color(k), 44), 13);
        Sound::play(Sfx::Combo);
    }
}

void Game::explodePlayer()
{
    const QPointF at = m_player->center();
    const QColor c = shipColor(m_player->ship());
    m_combat->burst(m_world, at, c, 36, 720, 26);
    m_combat->burst(m_world, at, Qt::white, 14, 420, 18);
    m_combat->ring(m_world, at, c, 160, 3.5, 0.5);
    m_combat->ring(m_world, at, Qt::white, 90, 2.4, 0.3);
    m_player->setOpacity(0);
    m_player->syncSprite();
    m_shake = 28;
    m_flash = 0.35;
    Sound::play(Sfx::BigExplode);
    if (!m_bot)
        Haptics::buzz(260);
}

void Game::updateOverlay(double dt)
{
    // Boss bar, nuke meter and banners.
    const auto stage = m_fight->stage();
    if (m_boss)
        m_hud->updateBoss(m_boss->hp(), m_boss->maxHp(), m_boss->descent01());
    else
        m_hud->updateBoss(0, 0, 0);
    // Progress of the level: kills towards its target, or towards the boss.
    if (stage == BossFight::Stage::Waves && !m_tutorial.active() && !m_endless) {
        const LevelInfo &info = levelInfo(m_level);
        const int kills = m_score.kills - m_killsOffset;
        const int target = info.isBoss() ? levelMode().bossAfterKills : info.killTarget;
        m_hud->progress(info.isBoss() ? QString("LEVEL %1   %2 comes in %3 kills").arg(m_level).arg(info.bossName)
                                            .arg(qMax(0, target - kills))
                                      : QString("LEVEL %1   %2 / %3").arg(m_level).arg(qMin(kills, target)).arg(target),
                        double(kills) / qMax(1, target));
    } else {
        m_hud->progress({});
    }
    m_hud->updateNuke(stage == BossFight::Stage::Fight, m_fight->nukes(), m_fight->charge(),
                      m_touchMode ? QString("button") : m_input.keysFor(Action::Nuke));

    if (stage == BossFight::Stage::Warning) {
        const bool on = qFloor(m_time * 4) % 2 == 0;
        m_hud->banner(on ? "BOSS INCOMING" : "", "get ready", QColor(255, 80, 100));
    } else if (stage == BossFight::Stage::Fight && m_boss && m_phaseBanner > 0) {
        m_phaseBanner -= dt;
        m_hud->banner(QString("PHASE %1").arg(m_bossPhase), Boss::phaseText(m_boss->variant(), m_bossPhase),
                      QColor(255, 90, 110));
    } else if (stage == BossFight::Stage::Fight && m_boss && m_boss->entering()) {
        m_hud->banner({}, QString("orbs of your colour are ABSORBED and charge the NUKE (%1) - so do minion kills")
                              .arg(m_touchMode ? QString("button") : m_input.keysFor(Action::Nuke).toUpper()));
    } else if (stage == BossFight::Stage::Won && !m_endless && !levelInfo(m_level).isBoss()) {
        m_hud->banner("LEVEL CLEAR", QString("score %1").arg(m_score.points), QColor(140, 240, 170));
    } else if (stage == BossFight::Stage::Won) {
        m_hud->banner("VICTORY", QString("score %1").arg(m_score.points), QColor(255, 220, 90));
    } else if (stage == BossFight::Stage::Lost) {
        const bool line = m_player->health() > 0;
        m_hud->banner("GAME OVER", line ? "the boss reached the line" : QString("score %1").arg(m_score.points),
                      QColor(255, 80, 100));
    } else if (stage == BossFight::Stage::Waves && !m_tutorial.showing() && m_levelTime < Balance::kLevelBannerTime) {
        const LevelInfo &level = levelInfo(m_level);
        m_hud->banner(QString("LEVEL %1").arg(m_level),
                      QString("%1  -  %2").arg(worldName(level.world), level.isBoss() ? level.bossName : level.name),
                      QColor(140, 220, 255));
    } else if (stage == BossFight::Stage::Endless && m_endlessTime < 2.5) {
        m_hud->banner("ENDLESS", "health restored - how long can you last?", QColor(255, 220, 90));
    } else {
        m_hud->banner({});
    }

    // A level that brings a new mechanic says so, once its banner is gone;
    // the boss says how it fights while it flies in.
    const LevelInfo &level = levelInfo(m_level);
    const bool newMechanic = level.introduces != MechNone && stage == BossFight::Stage::Waves
                             && m_levelTime >= Balance::kLevelBannerTime
                             && m_levelTime < Balance::kLevelBannerTime + Balance::kMechanicTipTime;
    if (newMechanic) {
        const MechanicInfo info = mechanicInfo(Mechanic(level.introduces));
        m_hud->tip(QString("NEW: %1").arg(info.title), info.tip, QColor(255, 220, 90));
    } else if (stage == BossFight::Stage::Fight && m_boss && m_boss->entering() && *level.bossTip) {
        m_hud->tip(level.bossName, level.bossTip, QColor(255, 120, 140));
    } else if (m_tutorial.showing() && stage == BossFight::Stage::Waves)
        m_hud->tip(m_tutorial.title(),
                   m_tutorial.subtitle(m_input.keysFor(Action::Fire),
                                       m_input.keysFor(Action::PrevShip) + " / " + m_input.keysFor(Action::SwitchShip),
                                       m_touchMode),
                   m_tutorial.active() ? shipColor(counterOf(m_tutorial.kind())).lighter(115) : QColor(255, 220, 90));
    else
        m_hud->tip({});
    // Shield bubble around the player (blinks when about to run out), and the
    // power-ups that are running, in the HUD.
    const double shield = m_player ? m_player->shieldLeft() : 0;
    m_shieldItem->setVisible(shield > 0 && (shield > 2 || qFloor(shield * 8) % 2 == 0));
    if (shield > 0) {
        const double r = qMax(m_player->size().width(), m_player->size().height()) * 0.55;
        m_shieldItem->setRect(QRectF(m_player->center() - QPointF(r, r), QSizeF(2 * r, 2 * r)));
    }
    QStringList powers;
    if (shield > 0)
        powers << QString("SHIELD %1s").arg(qCeil(shield));
    if (m_player && m_player->rapidLeft() > 0)
        powers << QString("RAPID %1s").arg(qCeil(m_player->rapidLeft()));
    m_hud->powers(powers.join("   "));
    if (m_heat && m_player) {
        const double heat[3] = {m_heat->level(ShipType::Speeder), m_heat->level(ShipType::Bomber),
                                m_heat->level(ShipType::Destroyer)};
        const bool locked[3] = {m_heat->overheated(ShipType::Speeder), m_heat->overheated(ShipType::Bomber),
                                m_heat->overheated(ShipType::Destroyer)};
        m_hud->heat(true, heat, locked, int(m_player->ship()));
    } else {
        const double none[3] = {0, 0, 0};
        const bool cool[3] = {false, false, false};
        m_hud->heat(false, none, cool, 0);
    }
    if (m_dark && m_player)
        m_darkItem->setCenter(m_player->center());
    m_wrongPopupCooldown = qMax(0.0, m_wrongPopupCooldown - dt);
    m_hintTime = qMax(0.0, m_hintTime - dt);
    if (m_hintTime > 0 && m_player && m_player->ship() != m_hintShip)
        m_hud->hint(QString("Wrong character! Use the %1: %2")
                        .arg(QString(shipName(m_hintShip)).toUpper(), pressText(m_hintShip)),
                    shipColor(m_hintShip).lighter(120));
    else
        m_hud->hint({});

    // Flash and screen shake.
    m_flash = qMax(0.0, m_flash - dt);
#ifdef Q_OS_WASM
    // The flash covers the whole screen: in the browser every change of it
    // repaints everything, so it fades in a few steps instead of every frame.
    m_flashItem->setOpacity(qMin(0.55, qCeil(m_flash * 1.8 / 0.11 - 1e-6) * 0.11));
#else
    m_flashItem->setOpacity(qMin(0.55, m_flash * 1.8));
#endif
    m_escapeFlash = qMax(0.0, m_escapeFlash - dt);
    m_escapeItem->setOpacity(m_escapeFlash / 0.45);
    m_shake *= qExp(-7.0 * dt);
    if (m_shake < 0.5 || !m_shakeOn)
        m_shake = 0;
    auto *rng = QRandomGenerator::global();
    const QPointF offset = m_shake > 0 ? QPointF((rng->generateDouble() * 2 - 1) * m_shake,
                                                 (rng->generateDouble() * 2 - 1) * m_shake)
                                       : QPointF();
    // Moving the view resets the cached background: only when shaking.
    const QRectF wanted = viewRect().translated(offset);
    if (wanted != sceneRect()) {
        setSceneRect(wanted);
        fitInView(sceneRect(), Qt::KeepAspectRatio);
    }
}

void Game::spawnStepDust()
{
    if (!m_player->steppedThisFrame())
        return;
    auto *rng = QRandomGenerator::global();
    const QPointF back = -m_player->velocity() * 0.08;   // dust trails behind
    for (int i = 0; i < Balance::kDustPerStep; ++i) {
        const QPointF jitter(rng->bounded(-12, 13), rng->bounded(-4, 5));
        const QPointF drift(back.x() + rng->bounded(-25, 26), -rng->bounded(10, 35));
        m_world.add(std::make_unique<Dust>(m_player->feet() + jitter, drift), 5);
    }
}
