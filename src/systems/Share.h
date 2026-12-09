#pragma once
#include <QDate>
#include <QString>

// The message for the end screen's "Share score": what a run did, and a
// dare to beat it. The link to the game is sent next to it (kShareUrl, with
// the dare after a daily: see Challenge::rivalQuery).
struct ShareInfo
{
    int points = 0;
    int level = 1;
    QString levelName;
    int stars = 0;              // 1-3 when the level was cleared, else 0
    bool daily = false;
    QDate day;                  // the daily challenge's day
    bool weekly = false;        // the weekly challenge (day = its Monday)
    QString twist;              // the week's twist, "Fast enemies"
    double endlessTime = 0;     // seconds lasted in endless, 0 if not endless
};

inline constexpr const char *kShareUrl = "https://therange.pages.dev";

QString shareMessage(const ShareInfo &info);
