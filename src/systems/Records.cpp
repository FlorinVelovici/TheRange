#include "systems/Records.h"
#include <QSettings>

namespace {
QString bestKey(Difficulty d) { return "records/best_" + difficultyKey(d); }
} // namespace

bool Records::submit(const RunResult &run)
{
    m_settings.beginGroup("last");
    m_settings.setValue("mode", difficultyKey(run.mode));
    m_settings.setValue("won", run.won);
    m_settings.setValue("points", run.points);
    m_settings.setValue("kills", run.kills);
    m_settings.setValue("ricochets", run.ricochets);
    m_settings.setValue("escaped", run.escaped);
    m_settings.setValue("time", run.time);
    m_settings.setValue("bestCombo", run.bestCombo);
    m_settings.endGroup();

    const bool record = run.points > best(run.mode);
    if (record)
        m_settings.setValue(bestKey(run.mode), run.points);
    m_settings.sync();
    return record;
}

int Records::best(Difficulty mode) const
{
    return m_settings.value(bestKey(mode), 0).toInt();
}

bool Records::hasLast() const
{
    return m_settings.contains("last/points");
}

RunResult Records::last() const
{
    RunResult r;
    r.mode = difficultyFromKey(m_settings.value("last/mode").toString());
    r.won = m_settings.value("last/won").toBool();
    r.points = m_settings.value("last/points").toInt();
    r.kills = m_settings.value("last/kills").toInt();
    r.ricochets = m_settings.value("last/ricochets").toInt();
    r.escaped = m_settings.value("last/escaped").toInt();
    r.time = m_settings.value("last/time").toDouble();
    r.bestCombo = m_settings.value("last/bestCombo").toInt();
    return r;
}

QString formatTime(double seconds)
{
    const int s = qMax(0, int(seconds));
    return QString("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QChar('0'));
}
