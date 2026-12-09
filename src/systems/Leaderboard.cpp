#include "systems/Leaderboard.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include "systems/Records.h"

namespace Leaderboard {

namespace {
QString modeKey(Difficulty mode)
{
    switch (mode) {
    case Difficulty::Easy: return "easy";
    case Difficulty::Hard: return "hard";
    default:               return "normal";
    }
}

QString modeName(const QString &key)
{
    return key.isEmpty() ? key : key.left(1).toUpper() + key.mid(1);
}
} // namespace

QString dailyBoard(QDate day) { return "daily:" + day.toString("yyyy-MM-dd"); }
QString levelBoard(int level, Difficulty mode) { return QString("level:%1:%2").arg(level).arg(modeKey(mode)); }
QString runBoard(Difficulty mode) { return "run:" + modeKey(mode); }
QString weekBoard(QDate monday) { return "week:" + monday.toString("yyyy-MM-dd"); }
QString endlessBoard(Difficulty mode) { return "endless:" + modeKey(mode); }

QString boardTitle(const QString &board)
{
    const QStringList p = board.split(':');
    if (p.value(0) == "daily")
        return "Daily " + p.value(1);
    if (p.value(0) == "level")
        return QString("Level %1 (%2)").arg(p.value(1), modeName(p.value(2)));
    if (p.value(0) == "run")
        return QString("Best run (%1)").arg(modeName(p.value(1)));
    if (p.value(0) == "week")
        return "Week of " + p.value(1);
    if (p.value(0) == "endless")
        return QString("Endless (%1)").arg(modeName(p.value(1)));
    return board;
}

QList<QString> browseBoards(QDate today, Difficulty mode)
{
    QList<QString> out{dailyBoard(today), weekBoard(today.addDays(1 - today.dayOfWeek()))};
    for (int i = 0; i < kDifficultyCount; ++i)
        out << runBoard(Difficulty(i));
    for (int i = 0; i < kDifficultyCount; ++i)
        out << endlessBoard(Difficulty(i));
    for (int level = 1; level <= 25; ++level)
        out << levelBoard(level, mode);
    return out;
}

std::optional<QList<Entry>> parseTop(const QByteArray &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject() || !doc.object().value("top").isArray())
        return std::nullopt;
    QList<Entry> out;
    for (const QJsonValue &v : doc.object().value("top").toArray()) {
        const QJsonObject o = v.toObject();
        out << Entry{o.value("rank").toInt(), o.value("name").toString().left(3), o.value("score").toInt(),
                     o.value("seconds").toDouble()};
    }
    return out;
}

QString table(const QList<Entry> &entries, const QString &you)
{
    if (entries.isEmpty())
        return "No scores yet: be the first!";
    QStringList lines;
    for (const Entry &e : entries)
        lines << QString("%1 %2. %3  %4  %5")
                     .arg(e.name == you ? QChar('>') : QChar(' '))
                     .arg(e.rank, 2)
                     .arg(e.name, -3)
                     .arg(e.score, 8)
                     .arg(formatTime(e.seconds), 6);
    return lines.join('\n');
}

std::optional<Placed> parsePlaced(const QByteArray &json)
{
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    if (!o.contains("rank"))
        return std::nullopt;
    return Placed{o.value("rank").toInt(), o.value("total").toInt()};
}

std::optional<Placed> parseYou(const QByteArray &json)
{
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    if (!o.value("you").isObject())
        return std::nullopt;
    return Placed{o.value("you").toObject().value("rank").toInt(), o.value("total").toInt()};
}

QString dailyLine(const QList<Entry> &top, std::optional<Placed> you)
{
    if (top.isEmpty())
        return "nobody yet today";
    QString line = QString("top %1 %2").arg(top.first().name).arg(top.first().score);
    if (you)
        line += you->rank == 1 ? QString(": you!") : QString(", you #%1").arg(you->rank);
    return line;
}

QString serverError(const QByteArray &json)
{
    return QJsonDocument::fromJson(json).object().value("error").toString();
}

QChar stepLetter(QChar letter, int step)
{
    const int i = letter.isUpper() && letter.unicode() <= 'Z' ? letter.unicode() - 'A' : 0;
    return QChar('A' + ((i + step) % 26 + 26) % 26);
}

bool allowedName(const QString &name)
{
    static const QStringList blocked{
        "ASS", "CUM", "COC", "COK", "CNT", "DIC", "DIK", "DIX", "FAG", "FCK", "FUC", "FUK", "FKU", "JIZ",
        "KKK", "NIG", "NGR", "NGA", "SEX", "SHT", "TIT", "TWT", "WNK", "NAZ", "KYS", "VAG", "HTL",
        "PUL", "PZD", "PIZ", "FUT", "MUE", "MUI", "CUR", "CRV", "FMM", "MTA"};
    return !blocked.contains(name);
}

QString cleanName(const QString &name)
{
    QString out;
    for (QChar c : name.toUpper())
        if (c >= 'A' && c <= 'Z' && out.size() < 3)
            out += c;
    while (out.size() < 3)
        out += 'A';
    return out;
}

} // namespace Leaderboard
