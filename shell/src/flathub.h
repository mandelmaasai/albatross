#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

// Apps from Flathub, installed for the profile that is logged in, without the
// administrator's rights. The work is done by the program "flatpak". There is
// one for the whole program, so that an installation goes on also if the view is
// left.
//
// Every app is shut in: of the user's files it only reaches ~/Albatross, and it
// cannot ask the system to run things for it. That is set before anything is
// installed or opened, and if it cannot be set, nothing is.
class Flathub : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Whether flatpak is on the computer.
    Q_PROPERTY(bool available READ available CONSTANT)
    // Whether Steam can be had: it is only made for x86.
    Q_PROPERTY(bool steamRuns READ steamRuns CONSTANT)
    // Each as {id, name, icon, version, size}.
    Q_PROPERTY(QVariantList installed READ installed NOTIFY installedChanged)
    // What the last search found, each as {id, name, icon, summary, installed}.
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
    // What was searched for, empty before any search.
    Q_PROPERTY(QString searched READ searched NOTIFY resultsChanged)
    Q_PROPERTY(bool searching READ searching NOTIFY searchingChanged)
    // The app that is being installed or removed, or empty.
    Q_PROPERTY(QString working READ working NOTIFY workingChanged)
    // Its name and picture, and whether it is being removed.
    Q_PROPERTY(QString workingName READ workingName NOTIFY workingChanged)
    Q_PROPERTY(QString workingIcon READ workingIcon NOTIFY workingChanged)
    Q_PROPERTY(bool removing READ removing NOTIFY workingChanged)
    // How far installing it has come, or -1 if that is not known.
    Q_PROPERTY(int percent READ percent NOTIFY percentChanged)
    // Apps waiting to be installed after it, in turn, each as {id, name, icon}.
    Q_PROPERTY(QVariantList queued READ queued NOTIFY queuedChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)

public:
    using QObject::QObject;

    bool available() const;
    bool steamRuns() const;
    QVariantList installed() const { return m_installed; }
    QVariantList results() const;
    QString searched() const { return m_searched; }
    bool searching() const { return m_searching; }
    QString working() const { return m_working; }
    QString workingName() const { return m_workingName; }
    QString workingIcon() const { return m_workingIcon; }
    bool removing() const { return m_removing; }
    int percent() const { return m_percent; }
    QVariantList queued() const { return m_queued; }
    QString problem() const { return m_problem; }

    // Looks up what is installed. Nothing is contacted.
    Q_INVOKABLE void refresh();
    // These two connect to Flathub.
    Q_INVOKABLE void search(const QString &text);
    // While another is being installed or removed, the app is queued, and installed by
    // itself when its turn comes.
    Q_INVOKABLE void install(const QString &id);
    // Takes an app out of the queue before it has begun.
    Q_INVOKABLE void unqueue(const QString &id);
    Q_INVOKABLE void remove(const QString &id);
    // Starts an installed app, in a window of its own.
    Q_INVOKABLE void open(const QString &id);
    // Starts it with one of the user's files. False if that cannot be done.
    Q_INVOKABLE bool openFile(const QString &id, const QString &path);

signals:
    void installedChanged();
    void resultsChanged();
    void searchingChanged();
    void workingChanged();
    void percentChanged();
    void queuedChanged();
    void problemChanged();
    // An installation or a removal has ended.
    void finished(const QString &id, const QString &name, const QString &icon, bool removed, bool ok);
    // An app was started, and has no window yet.
    void opened(const QString &id);

private:
    using Done = std::function<void(bool ok, const QString &output)>;

    // "with" is another program than flatpak to run.
    void run(const QStringList &arguments, const Done &done, const QString &with = {});
    void installWithFlatpak(const QString &id);
    void begin(const QString &id, bool removing);
    // The app's name and picture, as {id, name, icon}.
    QVariantMap describe(const QString &id) const;
    bool isQueued(const QString &id) const;
    // Installs the first of the queue, when nothing else is being done.
    void next();
    // Reads anew what is installed, and then says that the work has ended.
    void end(bool ok);
    void setPercent(int percent);
    void start(const QString &id, const QString &file);
    // Sets what apps may reach, and then goes on.
    void shutIn(const std::function<void()> &then, const std::function<void()> &otherwise = {});
    // Adds Flathub if it is not there, and then shuts in.
    void connectFirst(const std::function<void()> &then, const std::function<void()> &otherwise);
    void setProblem(const QString &problem);
    void setSearching(bool searching);
    bool isInstalled(const QString &id) const;
    void readInstalled(const std::function<void()> &then);

    QVariantList m_installed;
    QVariantList m_results;
    QString m_searched;
    QString m_working;
    QString m_workingName;
    QString m_workingIcon;
    bool m_removing = false;
    int m_percent = -1;
    QVariantList m_queued;
    QString m_problem;
    bool m_searching = false;
    bool m_connected = false;
    QString m_opened;
    QElapsedTimer m_sinceOpened;
    // So that an answer to an earlier search is not shown.
    int m_search = 0;
};
