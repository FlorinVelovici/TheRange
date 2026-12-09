#include "systems/Challenge.h"
#include <QRegularExpression>
#include <QSettings>
#include <QUrlQuery>
#include "systems/Records.h"

namespace Challenge {

QDate weekStart(QDate day)
{
    return day.addDays(1 - day.dayOfWeek());   // Monday is day 1
}

Twist twistFor(QDate monday)
{
    return Twist(int((monday.toJulianDay() / 7) % kTwistCount));
}

QString twistName(Twist twist)
{
    switch (twist) {
    case Twist::Fast:  return "Fast enemies";
    case Twist::Swarm: return "Swarm";
    case Twist::Glass: return "Glass cannon";
    case Twist::Dark:  return "Lights out";
    }
    return {};
}

QString twistText(Twist twist)
{
    switch (twist) {
    case Twist::Fast:  return "every enemy moves a third faster";
    case Twist::Swarm: return "enemies come half again as often";
    case Twist::Glass: return "two hearts only, double points";
    case Twist::Dark:  return "every level is in the dark";
    }
    return {};
}

quint32 weeklySeed(QDate monday)
{
    return dailySeed(monday) ^ 0x7ee4u;
}

void applyTwist(Twist twist, DifficultySettings &mode, bool &dark)
{
    switch (twist) {
    case Twist::Fast:
        mode.enemySpeed *= 1.33;
        break;
    case Twist::Swarm:
        mode.spawnInterval /= 1.5;
        break;
    case Twist::Glass:
        mode.playerHealth = 2;
        mode.scoreMultiplier *= 2;
        break;
    case Twist::Dark:
        dark = true;
        break;
    }
}

Streak played(QSettings &settings, QDate today)
{
    const QDate last = settings.value("streak/last").toDate();
    int days = settings.value("streak/days", 0).toInt();
    Streak s;
    if (last == today) {
        s.days = days;
        return s;   // already counted today
    }
    days = last.isValid() && last.addDays(1) == today ? days + 1 : 1;
    settings.setValue("streak/last", today);
    settings.setValue("streak/days", days);
    s.days = days;
    if (days % kStreakForStar == 0) {
        settings.setValue("streak/stars", bonusStars(settings) + 1);
        s.newStar = true;
    }
    return s;
}

int streakDays(QSettings &settings, QDate today)
{
    const QDate last = settings.value("streak/last").toDate();
    if (!last.isValid() || last.daysTo(today) > 1)
        return 0;
    return settings.value("streak/days", 0).toInt();
}

int bonusStars(QSettings &settings)
{
    return qMax(0, settings.value("streak/stars", 0).toInt());
}

QString streakLine(int days)
{
    if (days <= 0)
        return "Play every day for a bonus star every 7 days.";
    const int left = kStreakForStar - days % kStreakForStar;
    return QString("%1 %2 in a row: %3 more for a bonus star")
        .arg(days).arg(days == 1 ? "day" : "days").arg(left);
}

std::optional<Rival> parseRival(const QString &query, QDate today)
{
    const QUrlQuery q(query.startsWith('?') ? query.mid(1) : query);
    if (!q.hasQueryItem("beat") || !q.hasQueryItem("day"))
        return std::nullopt;
    bool ok = false;
    const int score = q.queryItemValue("beat").toInt(&ok);
    const QDate day = QDate::fromString(q.queryItemValue("day"), "yyyy-MM-dd");
    if (!ok || score <= 0 || score > 100000000 || !day.isValid() || day > today || day.daysTo(today) > 30)
        return std::nullopt;
    QString name = q.queryItemValue("by");
    if (!QRegularExpression("^[A-Z]{3}$").match(name).hasMatch())
        name.clear();
    return Rival{name, score, day};
}

QString rivalQuery(const Rival &rival)
{
    QString query = QString("?beat=%1&day=%2").arg(rival.score).arg(rival.day.toString("yyyy-MM-dd"));
    if (!rival.name.isEmpty())
        query += "&by=" + rival.name;
    return query;
}

QString rivalResult(const Rival &rival, int points)
{
    const QString who = rival.name.isEmpty() ? QString("your friend") : rival.name;
    if (points > rival.score)
        return QString("You beat %1's %2 by %3!").arg(who).arg(rival.score).arg(points - rival.score);
    return QString("%1 still leads: %2 to your %3").arg(rival.name.isEmpty() ? QString("Your friend") : who)
        .arg(rival.score).arg(points);
}

} // namespace Challenge
