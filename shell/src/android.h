#pragma once

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QFileSystemWatcher;
class QProcess;
class QTimer;

// Android apps with Google Play, through Waydroid (docs/decisions.md, 2027-01-01).
// An owner sets it up for the whole computer, with their password, under Settings,
// App stores; the work is done as administrator by /usr/libexec/albatross/android.
// Each profile then has its own Android, with its own apps and Google account.
//
// Nothing of Android runs until one of its apps is opened. Then the profile's
// Android starts, and the app comes in a window of its own; when the last one has
// closed, Albatross stops it (stop()), and with it Waydroid's service.
class Android : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Whether Android can be had on this computer: 64-bit x86 or ARM.
    Q_PROPERTY(bool runs READ runs CONSTANT)
    // Whether an owner has set it up on this computer.
    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)
    // "install" or "remove" while that is being done, or empty.
    Q_PROPERTY(QString working READ working NOTIFY workingChanged)
    // Whether the password was accepted, so that the work has begun.
    Q_PROPERTY(bool begun READ begun NOTIFY workingChanged)
    // How far it has come, or -1 if that is not known.
    Q_PROPERTY(int percent READ percent NOTIFY percentChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)
    // The profile's Android apps, Google Play among them, each as {id, name, icon}.
    Q_PROPERTY(QVariantList apps READ apps NOTIFY appsChanged)
    // Whether the profile's Android is running.
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    // The number by which Google knows the profile's Android, once looked up.
    Q_PROPERTY(QString deviceId READ deviceId NOTIFY deviceIdChanged)
    Q_PROPERTY(bool lookingUp READ lookingUp NOTIFY lookingUpChanged)

public:
    explicit Android(QObject *parent = nullptr);
    ~Android() override;

    bool runs() const;
    bool ready() const { return m_ready; }
    QString working() const { return m_working; }
    bool begun() const { return m_begun; }
    int percent() const { return m_percent; }
    QString problem() const { return m_problem; }
    QVariantList apps() const { return m_apps; }
    bool active() const;
    QString deviceId() const { return m_deviceId; }
    bool lookingUp() const { return m_lookingUp; }

    // Looks again at whether it is set up, and at the profile's apps.
    Q_INVOKABLE void refresh();
    // Sets it up for the whole computer, or removes it: an owner's password.
    Q_INVOKABLE void install(const QString &password);
    Q_INVOKABLE void remove(const QString &password);
    // Opens an app by its package name, starting Android first if it is not running.
    Q_INVOKABLE void open(const QString &id);
    // Stops the profile's Android, and Waydroid's service if nobody else uses it.
    Q_INVOKABLE void stop();
    // Opens an app in an Android started afresh, as after registering with Google.
    Q_INVOKABLE void openAfresh(const QString &id);
    // Starts Android if it is not running and reads the number to register with
    // Google, which Android makes a little while after it first starts.
    Q_INVOKABLE void lookUpDeviceId();
    // Puts the number where Paste takes it from, for Google's page in Firefox.
    Q_INVOKABLE void copyDeviceId() const;
    // Removes the profile's own Android, with its apps and Google account, once it
    // has stopped. Google Play stays on the computer.
    Q_INVOKABLE void clearOwn();

signals:
    void readyChanged();
    void workingChanged();
    void percentChanged();
    void problemChanged();
    void appsChanged();
    void activeChanged();
    void deviceIdChanged();
    void lookingUpChanged();
    // Setting it up or removing it has ended, after the password was accepted.
    void finished(bool removed, bool ok);
    // An app was opened, and has no window yet.
    void opened(const QString &id);
    // The profile's own Android was removed, or what went wrong.
    void cleared(bool ok);

private:
    using Done = std::function<void(int code, const QString &output)>;

    // Runs the program as administrator, with what it is given on standard input.
    void administer(const QString &command, const QByteArray &input, const Done &done,
                    bool followed = false);
    void change(const QString &command, const QString &password);
    void follow(const QByteArray &line);
    void startSession(const QStringList &arguments);
    void readLine(const QByteArray &line);
    void sessionEnded();
    void askForDeviceId();
    // Reads the number without starting Android or saying what went wrong, while it
    // runs: so that a new one, after Android was installed again, is known.
    void peekDeviceId();
    void setDeviceId(const QString &number);
    void readApps();
    void setProblem(const QString &problem);
    void setPercent(int percent);
    void setLookingUp(bool lookingUp);

    bool m_ready = false;
    QString m_working;
    bool m_begun = false;
    int m_percent = -1;
    QString m_problem;
    QVariantList m_apps;
    QString m_deviceId;
    bool m_lookingUp = false;
    // Looked for when Android is gone from the computer, once.
    bool m_forgotten = false;
    // The profile's Android, while it runs: the waydroid program that started it.
    QPointer<QProcess> m_session;
    // Whether it has started, so that apps can be opened in it.
    bool m_sessionReady = false;
    // Apps asked for while it was starting.
    QStringList m_waiting;
    // The app to open once Android has stopped, for openAfresh.
    QString m_afresh;
    // The profile's own Android is to be removed once it has stopped.
    bool m_clearing = false;
    void clearNow();
    QFileSystemWatcher *m_watcher = nullptr;
    QTimer *m_lookAgain = nullptr;
    int m_looks = 0;
    QTimer *m_peekAgain = nullptr;
    int m_peeks = 0;
};
