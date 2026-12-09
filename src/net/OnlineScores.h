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

    // Where the server is: kServer, or THERANGE_API (desktop) / ?api= (browser) for tests.
    static QString server();
    bool enabled() const { return !m_server.isEmpty(); }

    void top(const QString &board, int limit, Answer answer);
    void submit(const QString &board, const QString &name, int score, double seconds, Answer answer);

private:
    QNetworkAccessManager *m_net;
    QString m_server;
};
