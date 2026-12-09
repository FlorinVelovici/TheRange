#pragma once
#include <QByteArray>
#include <QDate>
#include <QList>
#include <QString>
#include <optional>
#include "core/Difficulty.h"

// Online leaderboards, the part without the network (server/leaderboard is
// the other end). A board is a name the server knows: "daily:2026-12-09",
// "level:7:normal" or "run:hard".
namespace Leaderboard {

QString dailyBoard(QDate day);
QString levelBoard(int level, Difficulty mode);
QString runBoard(Difficulty mode);
QString weekBoard(QDate monday);          // "week:2026-12-07"
QString endlessBoard(Difficulty mode);    // "endless:hard"
QString boardTitle(const QString &board);   // "Daily 2026-12-09", "Level 7 (Normal)", "Best run (Hard)"

// The boards the Leaderboards screen steps through: today's daily, this
// week's challenge, the best run and endless in each mode, then every level
// in `mode`.
QList<QString> browseBoards(QDate today, Difficulty mode);

struct Entry
{
    int rank = 0;
    QString name;
    int score = 0;
    double seconds = 0;
};
// The server's {"top": [...]}; nothing if the answer is not one.
std::optional<QList<Entry>> parseTop(const QByteArray &json);
// The table shown on screen; the row with `you` (your name) is marked.
QString table(const QList<Entry> &entries, const QString &you);

struct Placed { int rank = 0; int total = 0; };
std::optional<Placed> parsePlaced(const QByteArray &json);
// The board answer's "you" (asked with name=): your place, out of everyone on it.
std::optional<Placed> parseYou(const QByteArray &json);
// The main menu's daily line: "top ANA 9000, you #4", or "nobody yet today".
QString dailyLine(const QList<Entry> &top, std::optional<Placed> you);
QString serverError(const QByteArray &json);   // its "error", or ""

// Names are three letters, A to Z: one letter stepped up or down, wrapping.
QChar stepLetter(QChar letter, int step);
QString cleanName(const QString &name);   // three capital letters, "AAA" filled in
// Not a word nobody should see on a public board (the server has the same list).
bool allowedName(const QString &name);

} // namespace Leaderboard
