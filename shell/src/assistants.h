#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <functional>

// The AI assistants Claude (Anthropic) and ChatGPT (OpenAI): their apps, which an
// owner installs for the whole computer from the makers' own apt sources, and Ask,
// which hands a question to the app (docs/decisions.md, 2027-01-02). The work as
// administrator is done by /usr/libexec/albatross/assistants.
//
// Albatross itself sends nothing to either company. Ask only starts the app with
// the question filled in, through the app's own link, and the app waits for the
// person to send it.
class Assistants : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Whether the apps can be installed here: the program is there, on 64-bit x86
    // or ARM.
    Q_PROPERTY(bool available READ available CONSTANT)
    // "claude" or "chatgpt" while it is being installed or removed, or empty.
    Q_PROPERTY(QString working READ working NOTIFY workingChanged)
    Q_PROPERTY(bool removing READ removing NOTIFY workingChanged)
    // Whether the password was accepted, so that the work has begun.
    Q_PROPERTY(bool begun READ begun NOTIFY workingChanged)
    // How far it has come, or -1 if that is not known.
    Q_PROPERTY(int percent READ percent NOTIFY percentChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)
    // The text that was copied last, in any program, for Inks to offer to put the
    // answer in place of the text that was asked about. Read only here.
    Q_PROPERTY(QString copied READ copied NOTIFY copiedChanged)
    // The same, to be read: without the marks of Markdown, lists with bullets.
    Q_PROPERTY(QString readable READ readable NOTIFY copiedChanged)

public:
    explicit Assistants(QObject *parent = nullptr);

    bool available() const;
    QString working() const { return m_working; }
    bool removing() const { return m_removing; }
    bool begun() const { return m_begun; }
    int percent() const { return m_percent; }
    QString problem() const { return m_problem; }
    QString copied() const;
    QString readable() const;

    // An owner's password. An app that is already there is left as it is.
    Q_INVOKABLE void install(const QString &key, const QString &password);
    Q_INVOKABLE void remove(const QString &key, const QString &password);
    // The link that opens the app with the question written, not sent: such as
    // claude://claude.ai/new?q=... Empty for an assistant that is not known.
    Q_INVOKABLE static QString link(const QString &key, const QString &question);
    // The package of the app, as Packages knows it.
    Q_INVOKABLE static QString package(const QString &key);

signals:
    void workingChanged();
    void percentChanged();
    void problemChanged();
    void copiedChanged();
    // Installing or removing has ended, after the password was accepted.
    void finished(const QString &key, bool removed, bool ok);

private:
    using Done = std::function<void(int code, const QString &output)>;

    void change(const QString &command, const QString &key, const QString &password);
    void follow(const QByteArray &line);
    void setProblem(const QString &problem);
    void setPercent(int percent);

    QString m_working;
    bool m_removing = false;
    bool m_begun = false;
    int m_percent = -1;
    QString m_problem;
};
