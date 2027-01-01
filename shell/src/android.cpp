#include "android.h"
#include "progress.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QProcess>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QSysInfo>
#include <QTimer>
#include <QUrl>

#include <memory>
#include <utility>

namespace {

// The tests name programs and places of their own.
QString own() { return qEnvironmentVariable("ALBATROSS_ANDROID"); }

QString program()
{
    return own().isEmpty() ? QStringLiteral("/usr/libexec/albatross/android") : own();
}

QString waydroid()
{
    const QString mine = qEnvironmentVariable("ALBATROSS_WAYDROID");
    return mine.isEmpty() ? QStringLiteral("/usr/bin/waydroid") : mine;
}

// Written by the program when all is set up.
QString readyFile()
{
    const QString mine = qEnvironmentVariable("ALBATROSS_ANDROID_READY");
    return mine.isEmpty() ? QStringLiteral("/var/lib/albatross/android-ready") : mine;
}

QString dataHome()
{
    const QString set = qEnvironmentVariable("XDG_DATA_HOME");
    return set.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/share") : set;
}

// Where Waydroid puts a .desktop file for each of the profile's apps.
QString applications() { return dataHome() + QStringLiteral("/applications"); }

// Such as com.android.vending. Anything else is not passed on to a program.
bool isPackage(const QString &text)
{
    static const QRegularExpression form(
        QStringLiteral("^[A-Za-z][A-Za-z0-9_]*(\\.[A-Za-z0-9_]+)+$"));
    return form.match(text).hasMatch();
}

// After this many tries, five seconds apart, the number is not waited for any more.
constexpr int mostLooks = 36;

// What the program ends with while Android has not made the number yet.
constexpr int notYet = 2;

} // namespace

Android::Android(QObject *parent)
    : QObject(parent)
    , m_watcher(new QFileSystemWatcher(this))
    , m_lookAgain(new QTimer(this))
    , m_peekAgain(new QTimer(this))
{
    m_lookAgain->setInterval(5000);
    m_lookAgain->setSingleShot(true);
    connect(m_lookAgain, &QTimer::timeout, this, &Android::askForDeviceId);
    m_peekAgain->setInterval(20000);
    m_peekAgain->setSingleShot(true);
    connect(m_peekAgain, &QTimer::timeout, this, &Android::peekDeviceId);
    // An app added or removed in Android, and Android set up or removed by an owner.
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, &Android::refresh);
    refresh();
}

Android::~Android()
{
    // Android ends with Albatross, as the other apps do.
    if (m_session) {
        m_session->disconnect(this);
        QProcess stopping;
        stopping.start(waydroid(), {QStringLiteral("session"), QStringLiteral("stop")});
        stopping.waitForFinished(5000);
        if (!m_session->waitForFinished(3000))
            m_session->kill();
        if (own().isEmpty())
            QProcess::startDetached(QStringLiteral("sudo"),
                                    {QStringLiteral("-n"), program(), QStringLiteral("rest")});
        else
            QProcess::startDetached(program(), {QStringLiteral("rest")});
    }
}

bool Android::runs() const
{
    // The tests say which kind of processor the computer has.
    const QString set = qEnvironmentVariable("ALBATROSS_ARCH");
    const QString processor = set.isEmpty() ? QSysInfo::currentCpuArchitecture() : set;
    // Only on x86: Google's sign-in page never finishes loading in the Android for ARM
    // (docs/decisions.md, "Google Play through Waydroid").
    return processor == QStringLiteral("x86_64") && QFile::exists(program());
}

bool Android::active() const { return m_session != nullptr; }

void Android::setProblem(const QString &problem)
{
    if (m_problem == problem)
        return;
    m_problem = problem;
    emit problemChanged();
}

void Android::setPercent(int percent)
{
    if (m_percent == percent)
        return;
    m_percent = percent;
    emit percentChanged();
}

void Android::setLookingUp(bool lookingUp)
{
    if (m_lookingUp == lookingUp)
        return;
    m_lookingUp = lookingUp;
    emit lookingUpChanged();
}

void Android::refresh()
{
    const bool now = QFile::exists(readyFile());
    if (now != m_ready) {
        m_ready = now;
        emit readyChanged();
    }
    // Gone from the computer: a new Android will have a new number.
    if (!m_ready)
        setDeviceId({});
    readApps();
    // Watched: the folder of the file that says it is set up, and the apps.
    const QStringList folders = {QFileInfo(readyFile()).absolutePath(), applications()};
    for (const QString &folder : folders) {
        if (!m_watcher->directories().contains(folder) && QFileInfo(folder).isDir())
            m_watcher->addPath(folder);
    }
    // Android was removed while this profile's folder could not be reached: what
    // is left of the profile's own, which Android's programs wrote, is removed as
    // administrator.
    if (!m_ready && !m_forgotten && m_working.isEmpty() && runs()
        && QFileInfo::exists(dataHome() + QStringLiteral("/waydroid"))) {
        m_forgotten = true;
        administer(QStringLiteral("forget"), {}, [](int, const QString &) {});
    }
}

void Android::readApps()
{
    QVariantList found;
    if (m_ready) {
        const QDir folder(applications());
        const QStringList files = folder.entryList({QStringLiteral("waydroid.*.desktop")},
                                                   QDir::Files, QDir::Name);
        for (const QString &name : files) {
            const QString id = name.mid(9, name.size() - 9 - 8);
            if (!isPackage(id))
                continue;
            QFile file(folder.filePath(name));
            if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
                continue;
            QString shown;
            QString icon;
            bool hidden = false;
            bool inside = false;
            while (!file.atEnd()) {
                const QString line = QString::fromUtf8(file.readLine()).trimmed();
                if (line.startsWith(u'[')) {
                    inside = line == QStringLiteral("[Desktop Entry]");
                    continue;
                }
                const qsizetype at = line.indexOf(u'=');
                if (!inside || at < 0)
                    continue;
                const QString key = line.left(at).trimmed();
                const QString value = line.mid(at + 1).trimmed();
                if (key == QStringLiteral("Name"))
                    shown = value;
                else if (key == QStringLiteral("Icon"))
                    icon = value;
                else if (key == QStringLiteral("NoDisplay") || key == QStringLiteral("Hidden"))
                    hidden = hidden || value == QStringLiteral("true");
            }
            if (hidden || shown.isEmpty())
                continue;
            const QFileInfo picture(icon);
            found.append(QVariantMap{
                {QStringLiteral("id"), id},
                {QStringLiteral("name"), shown},
                {QStringLiteral("icon"), picture.isAbsolute() && picture.isReadable()
                                             ? QUrl::fromLocalFile(icon).toString()
                                             : QString()}});
        }
    }
    if (found != m_apps) {
        m_apps = found;
        emit appsChanged();
    }
}

void Android::administer(const QString &command, const QByteArray &input, const Done &done,
                         bool followed)
{
    QString run = program();
    QStringList arguments = {command};
    // What is done as administrator, which sudo lets through for this alone.
    if (own().isEmpty()) {
        arguments.prepend(run);
        arguments.prepend(QStringLiteral("-n"));
        run = QStringLiteral("sudo");
    }
    auto *process = new QProcess(this);
    // What apt and Waydroid say goes on to the journal.
    process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    auto all = std::make_shared<QByteArray>();
    auto rest = std::make_shared<QByteArray>();
    connect(process, &QProcess::readyReadStandardOutput, this,
            [this, process, all, rest, followed] {
                const QByteArray more = process->readAllStandardOutput();
                *all += more;
                if (followed) {
                    for (const QByteArray &line : progress::lines(*rest, more))
                        follow(line);
                }
            });
    connect(process, &QProcess::finished, this,
            [this, process, all, rest, done, followed](int code, QProcess::ExitStatus status) {
                const QByteArray last = process->readAllStandardOutput();
                *all += last;
                if (followed) {
                    for (const QByteArray &line : progress::lines(*rest, last))
                        follow(line);
                }
                process->deleteLater();
                done(status == QProcess::NormalExit ? code : -1, QString::fromUtf8(*all));
            });
    connect(process, &QProcess::errorOccurred, this, [process, done](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        done(-1, {});
    });
    process->start(run, arguments);
    if (!input.isEmpty())
        process->write(input);
    process->closeWriteChannel();
}

void Android::follow(const QByteArray &line)
{
    if (line == "begun") {
        m_begun = true;
        emit workingChanged();
        return;
    }
    // Installing the program is the first part, and downloading Android the rest.
    const int fromApt = progress::fromApt(line);
    if (fromApt >= 0 && m_begun && m_working == u"install") {
        setPercent(qMax(m_percent, fromApt * 15 / 100));
        return;
    }
    const int fromOwn = progress::own(line);
    if (fromOwn >= 0 && m_begun)
        setPercent(qMax(m_percent, fromOwn));
}

void Android::change(const QString &command, const QString &password)
{
    if (!m_working.isEmpty() || !runs() || password.isEmpty())
        return;
    if (command == u"remove")
        stop();
    setProblem({});
    setPercent(-1);
    m_begun = false;
    m_working = command;
    emit workingChanged();
    QByteArray input = password.toUtf8() + '\n';
    administer(command, input, [this, command](int code, const QString &output) {
        const bool ok = code == 0;
        if (!ok) {
            const QString words = progress::lastWords(output);
            setProblem(words.isEmpty() ? QStringLiteral("That did not work.") : words);
        }
        const bool begun = m_begun;
        m_begun = false;
        m_working.clear();
        setPercent(-1);
        emit workingChanged();
        m_forgotten = true;
        refresh();
        if (begun)
            emit finished(command == u"remove", ok);
    }, true);
    input.fill('\0');
}

void Android::install(const QString &password) { change(QStringLiteral("install"), password); }

void Android::remove(const QString &password) { change(QStringLiteral("remove"), password); }

void Android::startSession(const QStringList &arguments)
{
    auto *session = new QProcess(this);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    // Waydroid says when Android has started, which is read line by line.
    environment.insert(QStringLiteral("PYTHONUNBUFFERED"), QStringLiteral("1"));
    session->setProcessEnvironment(environment);
    session->setProcessChannelMode(QProcess::MergedChannels);
    auto rest = std::make_shared<QByteArray>();
    connect(session, &QProcess::readyReadStandardOutput, this, [this, session, rest] {
        for (const QByteArray &line : progress::lines(*rest, session->readAllStandardOutput()))
            readLine(line);
    });
    connect(session, &QProcess::finished, this, [this, session] {
        session->deleteLater();
        if (m_session == session)
            sessionEnded();
    });
    connect(session, &QProcess::errorOccurred, this, [this, session](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        session->deleteLater();
        if (m_session == session)
            sessionEnded();
    });
    m_session = session;
    m_sessionReady = false;
    emit activeChanged();
    session->start(waydroid(), arguments);
}

void Android::readLine(const QByteArray &line)
{
    // "Android with user 0 is ready": apps can be opened in it now.
    if (m_sessionReady || !line.contains("is ready"))
        return;
    m_sessionReady = true;
    m_peeks = 0;
    peekDeviceId();
    // Google's Assistant opens by itself and is not Google Play: it is turned off.
    administer(QStringLiteral("quiet"), {}, [](int, const QString &) {});
    const QStringList waiting = m_waiting;
    m_waiting.clear();
    for (const QString &id : waiting)
        QProcess::startDetached(waydroid(), {QStringLiteral("app"), QStringLiteral("launch"), id});
}

void Android::sessionEnded()
{
    m_peekAgain->stop();
    m_session = nullptr;
    m_sessionReady = false;
    m_waiting.clear();
    emit activeChanged();
    // Waydroid's service is stopped too, unless another profile's Android runs.
    administer(QStringLiteral("rest"), {}, [this](int, const QString &) {
        if (std::exchange(m_clearing, false)) {
            clearNow();
            return;
        }
        const QString afresh = std::exchange(m_afresh, {});
        if (!afresh.isEmpty())
            open(afresh);
    });
}

void Android::clearOwn()
{
    if (m_clearing)
        return;
    m_afresh.clear();
    if (m_session) {
        m_clearing = true;
        stop();
        return;
    }
    clearNow();
}

void Android::clearNow()
{
    administer(QStringLiteral("clear"), {}, [this](int code, const QString &output) {
        const bool ok = code == 0;
        setProblem(ok ? QString() : progress::lastWords(output));
        setDeviceId({});
        refresh();
        emit cleared(ok);
    });
}

void Android::open(const QString &id)
{
    if (!m_ready || !isPackage(id))
        return;
    if (!m_session) {
        // Waydroid starts Android and then opens the app.
        startSession({QStringLiteral("app"), QStringLiteral("launch"), id});
    } else if (m_sessionReady) {
        QProcess::startDetached(waydroid(), {QStringLiteral("app"), QStringLiteral("launch"), id});
    } else if (!m_waiting.contains(id)) {
        m_waiting.append(id);
    }
    emit opened(id);
}

void Android::stop()
{
    m_lookAgain->stop();
    setLookingUp(false);
    if (!m_session)
        return;
    // The program that started it ends when it has stopped.
    QProcess::startDetached(waydroid(), {QStringLiteral("session"), QStringLiteral("stop")});
}

void Android::openAfresh(const QString &id)
{
    if (!m_session) {
        open(id);
        return;
    }
    m_afresh = id;
    stop();
}

void Android::lookUpDeviceId()
{
    if (!m_ready || m_lookingUp)
        return;
    setProblem({});
    m_looks = 0;
    setLookingUp(true);
    if (!m_session)
        startSession({QStringLiteral("session"), QStringLiteral("start")});
    askForDeviceId();
}

void Android::setDeviceId(const QString &number)
{
    if (number == m_deviceId)
        return;
    m_deviceId = number;
    emit deviceIdChanged();
}

void Android::peekDeviceId()
{
    if (!m_session || m_lookingUp)
        return;
    ++m_peeks;
    administer(QStringLiteral("device-id"), {}, [this](int code, const QString &output) {
        const QString number = output.trimmed();
        static const QRegularExpression digits(QStringLiteral("^[0-9]{6,25}$"));
        if (code == 0 && digits.match(number).hasMatch())
            setDeviceId(number);
        else if (code == notYet && m_peeks < 6 && m_session)
            m_peekAgain->start();
    });
}

void Android::askForDeviceId()
{
    if (!m_lookingUp)
        return;
    ++m_looks;
    administer(QStringLiteral("device-id"), {}, [this](int code, const QString &output) {
        if (!m_lookingUp)
            return;
        const QString number = output.trimmed();
        static const QRegularExpression digits(QStringLiteral("^[0-9]{6,25}$"));
        if (code == 0 && digits.match(number).hasMatch()) {
            setDeviceId(number);
            setLookingUp(false);
        } else if (code == notYet && m_looks < mostLooks && m_session) {
            m_lookAgain->start();
        } else {
            setLookingUp(false);
            const QString words = progress::lastWords(output);
            setProblem(code == notYet || words.isEmpty()
                       ? QStringLiteral("Google Play has not made its number yet. Try again in a few minutes.")
                       : words);
        }
    });
}

void Android::copyDeviceId() const
{
    if (!m_deviceId.isEmpty())
        QGuiApplication::clipboard()->setText(m_deviceId);
}
