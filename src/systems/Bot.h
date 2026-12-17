#pragma once
#include <QPointF>
#include <QRandomGenerator>
#include <optional>
#include <vector>
#include "core/Types.h"

class Input;

// A simple player for --autoplay and the balance tool. It reads what a
// human would see and presses the same keys a human would, so it tests the
// real game. `skill` 1.0 reacts instantly and never picks the wrong
// character; lower values react later and sometimes get it wrong.
class Bot
{
public:
    struct Seen
    {
        QPointF player;           // centre
        ShipType ship;
        double playerSpeed;
        double playerRadius = 50;   // half the hitbox width
        // color: the character that kills (enemy) or absorbs (orb) it;
        // -1 if it can't be seen (darkness). A shielded escort can't be hurt yet.
        struct Thing { QPointF at; QPointF velocity; EnemyKind kind; double radius; quint64 id = 0; int color = -1;
                       bool shielded = false;
                       bool urgent = false; };   // the other one of a linked pair is down: now or never
        std::vector<Thing> enemies;
        std::vector<Thing> orbs;
        std::optional<QPointF> boss;
        int nukes = 0;
        bool overheated[3] = {false, false, false};   // guns that can't fire now
    };

    Bot(quint32 seed, double skill) : m_rng(seed), m_skill(skill) {}

    void drive(Input &input, const Seen &seen, double dt);

private:
    void hold(Input &input, int key, bool on);

    QRandomGenerator m_rng;
    double m_skill;
    double m_think = 0;           // seconds until the next decision
    int m_targetIndex = -1;
    quint64 m_targetId = 0;
    double m_wrongTimer = 0;      // a wrong pick is noticed after this
    QPointF m_target;
    std::optional<ShipType> m_wantShip;
    std::optional<ShipType> m_absorb;   // an orb it must soak
    EnemyKind m_targetKind = EnemyKind::Small;
    double m_goalX = 960;         // where it is walking to
    QPointF m_lastBoss;
    double m_bossVx = 0;
    double m_switchCooldown = 0;
    bool m_switchHeld = false;
    bool m_nukeHeld = false;
};
