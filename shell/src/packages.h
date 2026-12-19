#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QProcess;

// Apps from Debian's own archive, installed for the whole computer. The work is
// done by /usr/libexec/albatross/packages (distro/package/packages), which lets
// only the owner install and remove, with the owner's password, and only apps
// from Debian's "main". Searching and looking up what is installed is for
// everybody and needs no password.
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
    // Each as {id, name, icon, version, size, source: "debian", desktop}, where
    // desktop is the file that says how to start the app, or empty.
    Q_PROPERTY(QVariantList installed READ installed NOTIFY installedChanged)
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
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)

public:
    using QObject::QObject;

    bool available() const;
    QVariantList installed() const { return m_installed; }
    QVariantList results() const;
    QString searched() const { return m_searched; }
    bool searching() const { return m_searching; }
    QString working() const { return m_working; }
    QString workingName() const { return m_workingName; }
    QString workingIcon() const { return m_workingIcon; }
    bool removing() const { return m_removing; }
    bool begun() const { return m_begun; }
    int percent() const { return m_percent; }
    QString problem() const { return m_problem; }

    // Looks up what was installed from here. Nothing is contacted.
    Q_INVOKABLE void refresh();
    // Looks in the lists that are on the computer. Nothing is contacted.
    Q_INVOKABLE void search(const QString &text);
    // These connect to Debian's package servers, and need the password of the
    // owner of the computer.
    Q_INVOKABLE void install(const QString &name, const QString &password);
    Q_INVOKABLE void remove(const QString &name, const QString &password);
    Q_INVOKABLE void updateLists(const QString &password);
    // Starts an installed app, in a window of its own.
    Q_INVOKABLE void open(const QString &name);
    // Starts it with one of the user's files. False if it did not start.
    Q_INVOKABLE bool openFile(const QString &name, const QString &path);
    // The browser that comes with Albatross, which shows such as a PDF. It is
    // there also where no apps can be installed.
    Q_INVOKABLE bool hasBrowser() const;
    Q_INVOKABLE bool browse(const QString &path);

signals:
    void installedChanged();
    void resultsChanged();
    void searchingChanged();
    void workingChanged();
    void percentChanged();
    void problemChanged();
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
    bool start(const QString &name, const QString &file);
    void setProblem(const QString &problem);
    void setWorking(const QString &what);
    void setPercent(int percent);
    // One line of what the program writes while it installs or removes.
    void follow(const QByteArray &line);
    void readInstalled(const std::function<void()> &then);
    bool isInstalled(const QString &name) const;

    QVariantList m_installed;
    QVariantList m_results;
    QString m_searched;
    QString m_working;
    QString m_workingName;
    QString m_workingIcon;
    bool m_removing = false;
    bool m_begun = false;
    int m_percent = -1;
    QString m_problem;
    bool m_searching = false;
    int m_search = 0;
    QString m_opened;
    qint64 m_openedAt = 0;
};
