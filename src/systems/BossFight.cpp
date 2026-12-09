#include "systems/BossFight.h"
#include <QtGlobal>
#include "core/Balance.h"

bool BossFight::update(double dt, int totalKills)
{
    switch (m_stage) {
    case Stage::Waves:
        if (totalKills >= m_mode.bossAfterKills) {
            m_stage = Stage::Warning;
            m_warning = Balance::kBossWarningTime;
        }
        return false;
    case Stage::Warning:
        m_warning -= dt;
        if (m_warning <= 0) {
            m_stage = Stage::Fight;
            m_nukes = 1;   // start the fight with one ready
            m_kills = int(m_headStart * m_mode.killsPerNuke);   // a perk: the next one part charged
            return true;
        }
        return false;
    case Stage::Fight:
    case Stage::Endless:
    case Stage::Won:
    case Stage::Lost:
        return false;
    }
    return false;
}

void BossFight::addKills(int n)
{
    if (m_stage != Stage::Fight)
        return;
    m_kills += n;
    while (m_kills >= m_mode.killsPerNuke) {
        if (m_nukes >= Balance::kMaxNukes) {
            m_kills = m_mode.killsPerNuke;   // full: hold the bar at 100%
            break;
        }
        m_kills -= m_mode.killsPerNuke;
        ++m_nukes;
    }
}

bool BossFight::useNuke()
{
    if (m_stage != Stage::Fight || m_nukes <= 0)
        return false;
    --m_nukes;
    addKills(0);   // a full bar turns into a nuke as soon as there is room
    return true;
}

void BossFight::addAbsorbs(int n)
{
    if (m_stage != Stage::Fight)
        return;
    m_absorbs += n;
    addKills(m_absorbs / Balance::kAbsorbsPerKill);
    m_absorbs %= Balance::kAbsorbsPerKill;
}

double BossFight::charge() const
{
    return qBound(0.0, double(m_kills) / m_mode.killsPerNuke, 1.0);
}

void BossFight::grantNuke()
{
    if (m_stage != Stage::Fight)
        return;
    if (m_nukes < Balance::kMaxNukes)
        ++m_nukes;
    else
        m_kills = m_mode.killsPerNuke;
}
