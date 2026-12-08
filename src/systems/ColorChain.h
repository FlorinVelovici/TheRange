#pragma once
#include <QtGlobal>
#include "core/Types.h"

// Ikaruga's chains: three kills in a row of the same colour complete a chain,
// and chains in a row double the bonus. A kill of another colour in the
// middle of three breaks it. This rewards planning which colour to clear,
// not only switching fast (the combo already does that).
class ColorChain
{
public:
    static constexpr int kLength = 3;      // same-colour kills per chain
    static constexpr int kBase = 100;      // bonus of the first chain
    static constexpr int kMaxLevel = 6;    // 100, 200, 400 ... 3200

    // Returns the bonus (before the mode's multiplier) when a chain completes.
    int kill(ShipType color)
    {
        if (m_count > 0 && color != m_color) {   // mixed colours: broken
            m_level = 0;
            m_count = 0;
        }
        m_color = color;
        if (++m_count < kLength)
            return 0;
        m_count = 0;
        m_level = qMin(m_level + 1, kMaxLevel);
        m_best = qMax(m_best, m_level);
        return kBase << (m_level - 1);
    }
    void reset() { m_level = 0; m_count = 0; }

    int count() const { return m_count; }    // kills towards the current chain
    int level() const { return m_level; }    // chains in a row
    int best() const { return m_best; }
    ShipType color() const { return m_color; }

private:
    ShipType m_color = ShipType::Speeder;
    int m_count = 0;
    int m_level = 0;
    int m_best = 0;
};
