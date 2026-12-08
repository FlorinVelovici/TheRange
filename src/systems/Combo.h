#pragma once
#include <QtGlobal>

// Kills in quick succession with the right character build a combo that
// multiplies the points. A ricochet (wrong character) or getting hit breaks
// it, so the combo rewards switching fast and correctly: the game's core idea.
class Combo
{
public:
    static constexpr double kWindow = 3.0;   // seconds to the next kill
    static constexpr int kPerStep = 4;       // kills per +1 multiplier
    static constexpr int kMaxMultiplier = 4;

    void update(double dt)
    {
        if (m_chain > 0 && (m_timer -= dt) <= 0)
            m_chain = 0;
    }
    void kill()
    {
        ++m_chain;
        m_best = qMax(m_best, m_chain);
        m_timer = window();
    }
    void setBonus(double seconds) { m_bonus = seconds; }   // upgrade: a longer window
    double window() const { return kWindow + m_bonus; }
    void reset() { m_chain = 0; m_timer = 0; }

    int chain() const { return m_chain; }
    int best() const { return m_best; }
    double timeLeft01() const { return m_chain > 0 ? m_timer / window() : 0; }
    int multiplier() const { return qMin(kMaxMultiplier, 1 + m_chain / kPerStep); }

private:
    int m_chain = 0;
    int m_best = 0;
    double m_timer = 0;
    double m_bonus = 0;
};
