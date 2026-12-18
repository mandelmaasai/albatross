#include "suggestions.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace {

// How long after the last letter it is asked.
constexpr int pause = 400;
constexpr int shortest = 2;
constexpr int longest = 200;
// An answer is a few hundred bytes.
constexpr qint64 largest = 64 * 1024;

QString address()
{
    const QString own = qEnvironmentVariable("ALBATROSS_SUGGEST_URL");
    return own.isEmpty() ? QStringLiteral("https://duckduckgo.com/ac/") : own;
}

} // namespace

Suggestions::Suggestions(QObject *parent)
    : QObject(parent)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(pause);
    connect(&m_timer, &QTimer::timeout, this, &Suggestions::send);
}

void Suggestions::drop()
{
    m_timer.stop();
    if (QNetworkReply *reply = m_reply) {
        m_reply = nullptr;
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
    }
}

void Suggestions::ask(const QString &text)
{
    const QString wanted = text.trimmed().left(longest);
    if (wanted == m_text)
        return;
    drop();
    m_text = wanted;
    m_list.clear();
    if (wanted.size() >= shortest && address() != QLatin1String("none"))
        m_timer.start();
    emit changed();
}

void Suggestions::send()
{
    QUrl url(address());
    // Every sign is written out, or a "+" would be read as a space.
    url.setQuery(QStringLiteral("type=list&q=")
                         + QString::fromLatin1(QUrl::toPercentEncoding(m_text)),
                 QUrl::StrictMode);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Albatross"));
    request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    request.setAttribute(QNetworkRequest::CacheSaveControlAttribute, false);
    request.setTransferTimeout(5000);

    QNetworkReply *reply = m_network.get(request);
    m_reply = reply;
    connect(reply, &QNetworkReply::downloadProgress, this, [reply](qint64 got) {
        if (got > largest)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        m_reply = nullptr;
        // Without the internet there is simply nothing to suggest.
        if (reply->error() == QNetworkReply::NoError) {
            // ["what was asked", ["one", "two"]]
            const QJsonArray answer = QJsonDocument::fromJson(reply->readAll()).array();
            const QJsonArray found = answer.at(1).toArray();
            for (const QJsonValue &value : found) {
                const QString suggestion = value.toString().simplified();
                if (!suggestion.isEmpty() && m_list.size() < most)
                    m_list << suggestion;
            }
        }
        emit changed();
    });
    emit changed();
}
