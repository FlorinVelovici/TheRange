#include "net/OnlineScores.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrlQuery>
#ifdef Q_OS_WASM
#include <emscripten/val.h>
#endif

namespace {
// The deployed Worker (see server/leaderboard/wrangler.toml).
constexpr const char *kServer = "https://therange-leaderboard.florinvel22.workers.dev";
constexpr int kTimeoutMs = 8000;
} // namespace

OnlineScores::OnlineScores(QObject *parent)
    : QObject(parent), m_net(new QNetworkAccessManager(this)), m_server(server())
{
}

QString OnlineScores::server()
{
    QString url = QString::fromUtf8(kServer);
#ifdef Q_OS_WASM
    const emscripten::val search = emscripten::val::global("location")["search"];
    const QUrlQuery query(QString::fromStdString(search.as<std::string>()).mid(1));
    if (query.hasQueryItem("api"))
        url = query.queryItemValue("api", QUrl::FullyDecoded);
#else
    if (qEnvironmentVariableIsSet("THERANGE_API"))
        url = qEnvironmentVariable("THERANGE_API");
#endif
    while (url.endsWith('/'))
        url.chop(1);
    return url;
}

static void watch(QNetworkReply *reply, const OnlineScores::Answer &answer)
{
    QObject::connect(reply, &QNetworkReply::finished, reply, [reply, answer]() {
        const QByteArray body = reply->readAll();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        reply->deleteLater();
        if (reply->error() == QNetworkReply::NoError && status >= 200 && status < 300)
            answer(true, body, {});
        else if (status >= 400)   // the server said no, and says why
            answer(false, body, QJsonDocument::fromJson(body).object().value("error").toString());
        else
            answer(false, {}, "offline");
    });
}

void OnlineScores::top(const QString &board, int limit, Answer answer)
{
    if (!enabled()) {
        answer(false, {}, "offline");
        return;
    }
    QUrl url(m_server + "/scores");
    QUrlQuery q;
    q.addQueryItem("board", board);
    q.addQueryItem("limit", QString::number(limit));
    url.setQuery(q);
    QNetworkRequest request(url);
    request.setTransferTimeout(kTimeoutMs);
    watch(m_net->get(request), answer);
}

void OnlineScores::submit(const QString &board, const QString &name, int score, double seconds, Answer answer)
{
    if (!enabled()) {
        answer(false, {}, "offline");
        return;
    }
    QNetworkRequest request(QUrl(m_server + "/scores"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setTransferTimeout(kTimeoutMs);
    const QJsonObject body{{"board", board}, {"name", name}, {"score", score}, {"seconds", seconds}};
    watch(m_net->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact)), answer);
}
