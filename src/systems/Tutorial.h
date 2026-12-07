#pragma once
#include <QString>
#include "core/Types.h"

// The first run teaches the one rule that matters: one enemy kind at a time,
// with the character that kills it, before the waves get mixed.
// Pure logic: Game spawns only kind() while it is active.
class Tutorial
{
public:
    static constexpr int kKillsPerStep = 2;
    static constexpr double kStepTimeout = 30.0;   // s: never stuck on a step
    static constexpr double kOutroTime = 3.0;      // "now they come mixed"

    explicit Tutorial(bool on = false) : m_step(on ? 0 : kSteps + 1) {}

    bool active() const { return m_step < kSteps; }        // spawning one kind only
    bool showing() const { return m_step <= kSteps; }      // text still on screen
    EnemyKind kind() const { return EnemyKind(qMin(m_step, kSteps - 1)); }
    int step() const { return m_step; }

    void update(double dt);
    void kill();                     // a kill with the right character
    bool finishedThisFrame() const { return m_finished; }

    QString title() const;
    // fire, switch: key names to show (they can be remapped)
    QString subtitle(const QString &fire = "Space", const QString &switchKeys = "Q / E", bool touch = false) const;

private:
    static constexpr int kSteps = 3;   // Small, Medium, Big
    void advance();

    int m_step;
    int m_kills = 0;
    double m_time = 0;
    bool m_finished = false;
};
