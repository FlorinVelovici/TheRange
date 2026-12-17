#include "systems/Records.h"
#include <QDate>
#include <QSettings>
#include "core/Level.h"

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

namespace {
QString dailyKey(const QDate &day) { return "daily/" + day.toString("yyyyMMdd"); }
} // namespace

quint32 dailySeed(const QDate &day)
{
    // FNV-1a of the date, so the seed does not depend on Qt's hashing.
    quint32 h = 2166136261u;
    for (const QChar c : day.toString("yyyyMMdd")) {
        h ^= c.unicode();
        h *= 16777619u;
    }
    return h ? h : 1;   // 0 means "random" to the Game
}

bool Records::submitDaily(const QDate &day, int points)
{
    if (points <= dailyBest(day))
        return false;
    m_settings.setValue(dailyKey(day), points);
    return true;
}

int Records::dailyBest(const QDate &day) const
{
    return m_settings.value(dailyKey(day), 0).toInt();
}

// ---- Levels ------------------------------------------------------------------

namespace {
QString levelKey(int level, const char *what) { return QString("levels/%1/%2").arg(level).arg(what); }
} // namespace

int LevelProgress::unlocked() const
{
    int u = qBound(1, m_settings.value("levels/unlocked", 1).toInt(), kLevelCount);
    // A cleared last level opens the next one too: who beat level 25 before
    // world 6 came finds level 26 open.
    while (u < kLevelCount && stars(u) > 0)
        ++u;
    return u;
}

int LevelProgress::best(int level) const
{
    return m_settings.value(levelKey(level, "best"), 0).toInt();
}

int LevelProgress::stars(int level) const
{
    return qBound(0, m_settings.value(levelKey(level, "stars"), 0).toInt(), 3);
}

int LevelProgress::totalStars() const
{
    int total = 0;
    for (int i = 1; i <= kLevelCount; ++i)
        total += stars(i);
    return total;
}

bool LevelProgress::clear(int level, int points, int stars)
{
    if (level < 1 || level > kLevelCount)
        return false;
    const int before = unlocked();
    if (points > best(level))
        m_settings.setValue(levelKey(level, "best"), points);
    if (stars > this->stars(level))
        m_settings.setValue(levelKey(level, "stars"), qBound(1, stars, 3));
    const int next = qMin(kLevelCount, level + 1);
    const bool opened = next > before;
    if (opened)
        m_settings.setValue("levels/unlocked", next);
    m_settings.sync();
    return opened;
}
