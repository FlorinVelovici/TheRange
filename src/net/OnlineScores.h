#pragma once
#include <QObject>
#include <QString>
#include <functional>

class QNetworkAccessManager;

// Talks to the leaderboard server (server/leaderboard). Every call answers
// once, later, on the game's thread: with the server's JSON, or an empty
// body and a short reason when it could not be reached.
class OnlineScores : public QObject
{
public:
    using Answer = std::function<void(bool ok, const QByteArray &body, const QString &problem)>;

    explicit OnlineScores(QObject *parent = nullptr);

    // Where the server is: kServer once goLive() was called (the game does,
    // not the tests and tools), or THERANGE_API (desktop) / ?api= (browser).
    static QString server();
    static void goLive();
    bool enabled() const { return !m_server.isEmpty(); }

    // `name`: also ask for that name's place ("you" in the answer).
    void top(const QString &board, int limit, Answer answer, const QString &name = {});
    // Counts players for the stats: "visit" once at start, "run" per game.
    void count(const QString &kind);
    void submit(const QString &board, const QString &name, int score, double seconds, Answer answer);

private:
    QNetworkAccessManager *m_net;
    QString m_server;
};
