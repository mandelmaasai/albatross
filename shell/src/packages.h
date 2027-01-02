#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QFileSystemWatcher;
class QProcess;

// Apps from Debian's own archive, installed for the whole computer, and the apps
// that were installed by hand with apt or from a .deb file. The work is done by
// /usr/libexec/albatross/packages (distro/package/packages), which installs only
// apps from Debian's "main" and asks for the profile's password to install and
// remove. Searching and looking up what is installed is for everybody and needs
// no password.
//
// Unlike an app from Flathub, such an app is not shut in: it reaches every file
// of the profile that runs it. That is said where it is installed. There is one
// of this for the whole program, so that an installation goes on also if the
// view is left.
class Packages : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Whether this computer has Debian's packages to offer.
    Q_PROPERTY(bool available READ available CONSTANT)
    // Each as {id, name, icon, version, size, source: "debian", origin, desktop,
    // command, parts}. origin is where it comes from, as it is shown. desktop is
    // the file that says how to start the app, or empty. A package without a
    // window that brought apps with windows has them in parts, each as {name,
    // icon, desktop, command}, and no desktop of its own.
    Q_PROPERTY(QVariantList installed READ installed NOTIFY installedChanged)
    // What is installed has been looked up at least once.
    Q_PROPERTY(bool listed READ listed NOTIFY listedChanged)
    // What the last search found, each as {id, name, summary, icon, installed}, where icon
    // comes from AppStream's data and is often empty.
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
    Q_PROPERTY(QString searched READ searched NOTIFY resultsChanged)
    Q_PROPERTY(bool searching READ searching NOTIFY searchingChanged)
    // The package that is being installed or removed, or "lists", or empty.
    Q_PROPERTY(QString working READ working NOTIFY workingChanged)
    // Its name and picture, and whether it is being removed.
    Q_PROPERTY(QString workingName READ workingName NOTIFY workingChanged)
    Q_PROPERTY(QString workingIcon READ workingIcon NOTIFY workingChanged)
    Q_PROPERTY(bool removing READ removing NOTIFY workingChanged)
    // An app is being installed or removed, and the password has been accepted.
    Q_PROPERTY(bool begun READ begun NOTIFY workingChanged)
    // How far installing it has come, or -1 if that is not known.
    Q_PROPERTY(int percent READ percent NOTIFY percentChanged)
    // Apps waiting to be installed after it, in turn, each as {id, name, icon}. They are
    // installed with the password given for what is being done, which is kept only until
    // the queue is empty.
    Q_PROPERTY(QVariantList queued READ queued NOTIFY queuedChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)
    // Debian's spell check languages (hunspell-*), each as {id, size, installed}, size
    // being what is downloaded, in bytes. Read from the lists on the computer.
    Q_PROPERTY(QVariantList dictionaries READ dictionaries NOTIFY dictionariesChanged)

public:
    explicit Packages(QObject *parent = nullptr);

    bool available() const;
    QVariantList installed() const { return m_installed; }
    bool listed() const { return m_listed; }
    QVariantList results() const;
    QString searched() const { return m_searched; }
    bool searching() const { return m_searching; }
    QString working() const { return m_working; }
    QString workingName() const { return m_workingName; }
    QString workingIcon() const { return m_workingIcon; }
    bool removing() const { return m_removing; }
    bool begun() const { return m_begun; }
    int percent() const { return m_percent; }
    QVariantList queued() const { return m_queued; }
    QString problem() const { return m_problem; }
    QVariantList dictionaries() const { return m_dictionaries; }

    // Looks up what is installed. Nothing is contacted. It is also done by itself
    // when something has been installed or removed.
    Q_INVOKABLE void refresh();
    // Looks in the lists that are on the computer. Nothing is contacted.
    Q_INVOKABLE void search(const QString &text);
    // These need the profile's password, and are not for a restricted profile.
    // Installing and updating the lists connect to Debian's package servers.
    Q_INVOKABLE void install(const QString &name, const QString &password);
    Q_INVOKABLE void remove(const QString &name, const QString &password);
    Q_INVOKABLE void updateLists(const QString &password);
    // A spell check language from Debian's own archive, such as "hunspell-de-de"
    // (Settings, Regional settings). Not for a restricted profile.
    Q_INVOKABLE void installDictionary(const QString &name, const QString &password);
    // Looks up the spell check languages. Nothing is contacted.
    Q_INVOKABLE void listDictionaries();
    // While something is being done, puts an app in the queue, to be installed with the
    // same password when its turn comes; if that password was wrong, it is not.
    Q_INVOKABLE void enqueue(const QString &name);
    // Takes an app out of the queue before it has begun.
    Q_INVOKABLE void unqueue(const QString &name);
    // Starts an installed app, in a window of its own. desktop says which of
    // its parts, for a package that has more than one.
    Q_INVOKABLE void open(const QString &name, const QString &desktop = QString());
    // Starts it with one of the user's files. False if it did not start.
    Q_INVOKABLE bool openFile(const QString &name, const QString &path,
                              const QString &desktop = QString());
    // Starts it with a link of its own kind, such as claude://claude.ai/new?q=...,
    // which the app takes in place of a file. Not a file: link. False if it did not
    // start.
    Q_INVOKABLE bool openLink(const QString &name, const QString &link,
                              const QString &desktop = QString());
    // The browser that comes with Albatross, which shows such as a PDF. It is
    // there also where no apps can be installed.
    Q_INVOKABLE bool hasBrowser() const;
    Q_INVOKABLE bool browse(const QString &path);
    // Firefox without a page, so that it opens as it was left. False without it.
    Q_INVOKABLE bool startBrowser();

signals:
    void installedChanged();
    void listedChanged();
    void resultsChanged();
    void searchingChanged();
    void workingChanged();
    void percentChanged();
    void queuedChanged();
    void problemChanged();
    void dictionariesChanged();
    // An installation or a removal that had begun has ended.
    void finished(const QString &id, const QString &name, const QString &icon, bool removed, bool ok);
    // An app was started, and has no window yet.
    void opened(const QString &id);

private:
    using Done = std::function<void(bool ok, const QString &output)>;

    // Runs the program with the arguments. What goes on standard input is
    // written to it. With "asAdministrator" it is run through sudo.
    void run(const QStringList &arguments, const QByteArray &input, bool asAdministrator,
             const Done &done, bool followed = false);
    void change(const QString &command, const QString &name, const QString &password);
    // The app's name and picture, as {id, name, icon}.
    QVariantMap describe(const QString &name) const;
    bool isQueued(const QString &name) const;
    // After something has been done: the first of the queue, or else the password forgotten.
    // When the password was not taken, the queue is given up.
    void next(bool passwordTaken);
    void forgetPassword();
    bool start(const QString &name, const QString &file, const QString &desktop);
    // Looks for changes in the folders where dpkg and the menu keep theirs.
    void watch();
    void setProblem(const QString &problem);
    void setWorking(const QString &what);
    void setPercent(int percent);
    // One line of what the program writes while it installs or removes.
    void follow(const QByteArray &line);
    void readInstalled(const std::function<void()> &then);
    bool isInstalled(const QString &name) const;

    QVariantList m_installed;
    bool m_listed = false;
    int m_list = 0;
    QFileSystemWatcher *m_watcher = nullptr;
    // Waits until the changes have stopped.
    QTimer m_changed;
    QVariantList m_results;
    QString m_searched;
    QString m_working;
    QString m_workingName;
    QString m_workingIcon;
    bool m_removing = false;
    bool m_begun = false;
    int m_percent = -1;
    QVariantList m_queued;
    // The password of what is being done, for the queue.
    QByteArray m_password;
    QString m_problem;
    QVariantList m_dictionaries;
    bool m_searching = false;
    int m_search = 0;
    QString m_opened;
    qint64 m_openedAt = 0;
};

// The browser that comes with Albatross (Firefox), or empty if there is none.
QString browserProgram();
