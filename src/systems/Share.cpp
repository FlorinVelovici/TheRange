#include "systems/Share.h"
#include "systems/Records.h"

QString shareMessage(const ShareInfo &info)
{
    const QString points = QString::number(info.points);
    if (info.weekly)
        return QString("TheRange weekly challenge (%1): %2 points. Same waves for everyone this week, can you beat me?")
            .arg(info.twist, points);
    if (info.daily)
        return QString("TheRange daily challenge %1: %2 points. Same waves for everyone today, can you beat me?")
            .arg(info.day.toString("yyyy-MM-dd"), points);
    if (info.endlessTime > 0)
        return QString("I lasted %1 in TheRange's endless mode, with %2 points. Can you last longer?")
            .arg(formatTime(info.endlessTime), points);
    const QString level = QString("level %1 (%2)").arg(info.level).arg(info.levelName);
    if (info.stars > 0) {
        QString stars;
        for (int i = 1; i <= 3; ++i)
            stars += i <= info.stars ? QChar(0x2605) : QChar(0x2606);   // filled / empty star
        return QString("I cleared %1 of TheRange with %2 and %3 points. Can you beat it?")
            .arg(level, stars, points);
    }
    return QString("I scored %1 points on %2 of TheRange. Can you beat it?").arg(points, level);
}
