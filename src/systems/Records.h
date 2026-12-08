#pragma once
#include <QString>
#include <QtGlobal>
#include "core/Difficulty.h"

class QSettings;
class QDate;

// The daily challenge: the same waves for everyone on the same (UTC) day.
quint32 dailySeed(const QDate &day);

// How a run ended. Kept as the "last game" and compared with the high score.
struct RunResult
{
    Difficulty mode = Difficulty::Normal;
    bool won = false;
    int points = 0;
    int kills = 0;
    int ricochets = 0;
    int escaped = 0;
    double time = 0;   // seconds
    int bestCombo = 0;
};

// High score per mode and the last game, saved with QSettings (the 2019
// "LastGameInfo" always showed 0: it read a brand new, empty scoreboard).
class Records
{
public:
    explicit Records(QSettings &settings) : m_settings(settings) {}

    // Saves the run as the last game; returns true if it is a new high score.
    bool submit(const RunResult &run);

    int best(Difficulty mode) const;

    // Daily challenge: a separate best score for each day.
    bool submitDaily(const QDate &day, int points);   // true if a new best for the day
    int dailyBest(const QDate &day) const;
    bool hasLast() const;
    RunResult last() const;

private:
    QSettings &m_settings;
};

// Which levels are open, and the best score and stars of each, saved with
// QSettings (levels/unlocked, levels/<n>/best, levels/<n>/stars).
class LevelProgress
{
public:
    explicit LevelProgress(QSettings &settings) : m_settings(settings) {}

    int unlocked() const;              // the highest level you may play (1 at first)
    bool isUnlocked(int level) const { return level >= 1 && level <= unlocked(); }
    int best(int level) const;
    int stars(int level) const;        // 0 = never cleared
    int totalStars() const;
    // A cleared level: keeps the best score and stars and opens the next one.
    // Returns true if that opened a level for the first time.
    bool clear(int level, int points, int stars);

private:
    QSettings &m_settings;
};

QString formatTime(double seconds);   // "2:05"
