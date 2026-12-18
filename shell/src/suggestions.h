#pragma once

#include <QNetworkAccessManager>
// Whole, not only named: Qt 6.8 needs that for the QPointer below.
#include <QNetworkReply>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

// Searches on the internet that DuckDuckGo, or Google if that is chosen, suggests
// for what is typed in the search box, as a browser does in its own. This is the
// only thing the box sends anywhere (docs/privacy.md): the text itself, without
// cookies, and only when one has stopped typing for a moment. With
// ALBATROSS_SUGGEST_URL another address is asked, or none at all when it is "none".
class Suggestions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // "google", and anything else is DuckDuckGo.
    Q_PROPERTY(QString engine READ engine WRITE setEngine NOTIFY changed)
    // At most five, for what was asked last.
    Q_PROPERTY(QStringList list READ list NOTIFY changed)
    // Asked, or about to, and not answered yet.
    Q_PROPERTY(bool waiting READ waiting NOTIFY changed)

public:
    static constexpr int most = 5;

    explicit Suggestions(QObject *parent = nullptr);

    QString engine() const { return m_engine; }
    void setEngine(const QString &engine);
    QStringList list() const { return m_list; }
    bool waiting() const { return m_timer.isActive() || m_reply; }

    // Too short a text, or an empty one, only takes away what was there.
    Q_INVOKABLE void ask(const QString &text);

signals:
    void changed();

private:
    void send();
    void drop();

    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
    QTimer m_timer;
    QString m_engine = QStringLiteral("duckduckgo");
    QString m_text;
    QStringList m_list;
};
