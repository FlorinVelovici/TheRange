#pragma once
#include <QDate>
#include <QString>
#include <optional>
#include "core/Difficulty.h"

class QSettings;

// The weekly challenge, the streak of days played, and a friend's dare: the
// parts without the game (Game uses them, tests check them).
namespace Challenge {

// ---- Weekly challenge: the same waves for everyone from Monday to Sunday,
// with a twist that changes every week.
enum class Twist { Fast, Swarm, Glass, Dark };
constexpr int kTwistCount = 4;

QDate weekStart(QDate day);                  // that week's Monday
Twist twistFor(QDate monday);
QString twistName(Twist twist);              // "Fast enemies"
QString twistText(Twist twist);              // what it does, one line
quint32 weeklySeed(QDate monday);
// The twist on the level's numbers; `dark` turns the lights out.
void applyTwist(Twist twist, DifficultySettings &mode, bool &dark);

// ---- Streak: days in a row with at least one game. Every 7 days in a row
// give a bonus star for the Workshop.
constexpr int kStreakForStar = 7;
struct Streak
{
    int days = 0;          // 0: none (the last game was before yesterday)
    bool newStar = false;  // this game's day earned a bonus star
};
// A game ended today: counts the day, gives a star every 7th day in a row.
Streak played(QSettings &settings, QDate today);
int streakDays(QSettings &settings, QDate today);   // without changing it
int bonusStars(QSettings &settings);
QString streakLine(int days);                        // "3 days in a row: 4 more for a star"

// ---- A friend's dare: the link "Share score" sends after a daily challenge
// (?beat=4321&by=FLO&day=2026-12-09) plays that day's waves against them.
struct Rival
{
    QString name;   // three letters, or empty
    int score = 0;
    QDate day;
};
// From the page's query; nothing if it is not a sane dare (bad numbers, a
// day in the future or more than 30 days ago).
std::optional<Rival> parseRival(const QString &query, QDate today);
QString rivalQuery(const Rival &rival);
QString rivalResult(const Rival &rival, int points);   // "You beat FLO's 4321!"

} // namespace Challenge
