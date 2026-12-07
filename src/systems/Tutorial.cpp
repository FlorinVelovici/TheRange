#include "systems/Tutorial.h"
#include "systems/Rules.h"

void Tutorial::update(double dt)
{
    m_finished = false;
    if (!showing())
        return;
    m_time += dt;
    if (active() ? m_time >= kStepTimeout : m_time >= kOutroTime)
        advance();
}

void Tutorial::kill()
{
    if (active() && ++m_kills >= kKillsPerStep)
        advance();
}

void Tutorial::advance()
{
    ++m_step;
    m_kills = 0;
    m_time = 0;
    if (m_step == kSteps)
        m_finished = true;   // the outro starts; waves are mixed from now on
}

QString Tutorial::title() const
{
    if (!active())
        return "Now they come mixed. Good luck!";
    const ShipType s = counterOf(kind());
    return QString("%1 enemies: only the %2 can destroy them")
        .arg(QString(enemyName(kind())).toUpper(), QString(shipName(s)).toUpper());
}

QString Tutorial::subtitle(const QString &fire, const QString &switchKeys, bool touch) const
{
    if (!active())
        return "an enemy that reaches the ground costs a life";
    const ShipType s = counterOf(kind());
    if (touch) {
        static const char *const kColours[] = {"cyan", "magenta", "orange"};
        return QString("hold the %1 button: it becomes the %2 and fires   %3/%4")
            .arg(kColours[int(s)], shipName(s)).arg(m_kills).arg(kKillsPerStep);
    }
    return QString("press %1 (or %2) for the %3, hold %4 to fire   %5/%6")
        .arg(int(s) + 1).arg(switchKeys, shipName(s), fire.toUpper()).arg(m_kills).arg(kKillsPerStep);
}
