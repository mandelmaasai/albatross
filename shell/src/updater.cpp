#include "updater.h"

#include "profiles.h"
#include "progress.h"

#include <QDir>
#include <QProcess>
#include <QStandardPaths>

namespace {

// The tests name a program of their own.
QString own() { return qEnvironmentVariable("ALBATROSS_UPDATER"); }

// flatpak, which the tests also stand in for.
QString flatpak()
{
    const QString own = qEnvironmentVariable("ALBATROSS_FLATPAK");
    return own.isEmpty() ? QStandardPaths::findExecutable(QStringLiteral("flatpak")) : own;
}

}

bool Updater::available() const { return Profiles::system() || !own().isEmpty(); }

void Updater::setState(const QString &state)
{
    m_state = state;
    emit changed();
}

// Albatross and Debian are the first part of the whole, and Flathub the rest.
void Updater::reach(int percent)
{
    setPercent(qMax(m_percent, percent * m_share / 100));
}

void Updater::setPercent(int percent)
{
    if (m_percent == percent)
        return;
    m_percent = percent;
    emit percentChanged();
}

// The program says which share of the whole each step is ("part 0 30 fetch").
// Without that, fetching Albatross is the first two fifths and installing it the
// rest.
void Updater::follow(const QByteArray &line)
{
    if (line == "begun") {
        m_begun = true;
        emit changed();
        return;
    }
    if (line.startsWith("part ")) {
        const QList<QByteArray> fields = line.split(' ');
        m_from = qBound(0, fields.value(1).toInt(), 100);
        m_to = qBound(m_from, fields.value(2).toInt(), 100);
        m_stage = QString::fromUtf8(fields.value(3));
        m_parts = true;
        emit changed();
        reach(m_from);
        return;
    }
    const int fetched = progress::own(line);
    const int installed = progress::fromApt(line);
    if (!m_parts) {
        const QString stage = fetched >= 0 ? QStringLiteral("fetch")
                              : installed >= 0 ? QStringLiteral("albatross") : QString();
        if (!stage.isEmpty() && stage != m_stage) {
            m_stage = stage;
            emit changed();
        }
        m_from = fetched >= 0 ? 0 : 40;
        m_to = fetched >= 0 ? 40 : 100;
    }
    const int step = fetched >= 0 ? fetched : installed;
    if (step >= 0)
        reach(m_from + step * (m_to - m_from) / 100);
}

void Updater::check()
{
    if (m_process)
        return;
    m_problem.clear();
    m_version.clear();
    m_notes.clear();
    m_debian = 0;
    m_firefox.clear();
    m_linux.clear();
    m_others = 0;
    m_flathub = 0;
    m_flathubApps.clear();
    setState(QStringLiteral("checking"));
    run(QStringLiteral("check"));
}

// Only an app that is installed sends Albatross to Flathub to look.
bool Updater::hasFlathubApps() const
{
    if (flatpak().isEmpty())
        return false;
    const QDir apps(QDir::homePath() + QStringLiteral("/.local/share/flatpak/app"));
    return !apps.entryList(QDir::Dirs | QDir::NoDotAndDotDot).isEmpty();
}

void Updater::install(const QString &password)
{
    if (m_process || m_state != u"found")
        return;
    m_problem.clear();
    m_begun = false;
    m_installedAlbatross = false;
    m_installedDebian = false;
    m_installedFlathub = false;
    m_stage.clear();
    setPercent(-1);
    m_share = !needsPassword() ? 0 : m_flathub > 0 ? 80 : 100;
    setState(QStringLiteral("installing"));
    if (needsPassword())
        run(QStringLiteral("install"), password);
    else
        installFlathub();
}

// As the profile, after Albatross and Debian if they had updates too. Then what
// no app needs any more is taken away.
void Updater::installFlathub()
{
    m_stage = QStringLiteral("flathub");
    m_begun = true;
    emit changed();
    if (m_share > 0)
        setPercent(m_share);
    runFlatpak(QStringLiteral("flathub-update"),
               {QStringLiteral("update"), QStringLiteral("--user"), QStringLiteral("--noninteractive")});
}

void Updater::checkFirefox()
{
    if (m_process || !available())
        return;
    m_firefoxState = QStringLiteral("checking");
    emit changed();
    run(QStringLiteral("firefox-check"));
}

void Updater::installFirefox()
{
    if (m_process || m_firefoxState != u"found")
        return;
    m_problem.clear();
    m_begun = false;
    m_stage.clear();
    setPercent(-1);
    m_share = 100;
    m_firefoxState = QStringLiteral("installing");
    emit changed();
    run(QStringLiteral("firefox"));
}

void Updater::run(const QString &command, const QString &password)
{
    QString program = own().isEmpty() ? QStringLiteral("/usr/libexec/albatross/update") : own();
    QStringList arguments{command};
    // All of it is for the administrator, which sudo lets through for this alone.
    if (own().isEmpty()) {
        arguments.prepend(program);
        arguments.prepend(QStringLiteral("-n"));
        program = QStringLiteral("sudo");
    }
    start(command, program, arguments, password);
}

void Updater::runFlatpak(const QString &command, const QStringList &arguments)
{
    start(command, flatpak(), arguments, {});
}

void Updater::start(const QString &command, const QString &program, const QStringList &arguments,
                    const QString &password)
{
    // What flatpak says of how far it has come cannot be read.
    const bool followed = !command.startsWith(u"flathub");
    m_from = 0;
    m_to = 40;
    m_parts = false;
    m_process = new QProcess(this);
    // What apt and the like say goes on to the journal.
    m_process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    m_written.clear();
    m_line.clear();
    connect(m_process, &QProcess::readyReadStandardOutput, this, [this, followed] {
        const QByteArray more = m_process->readAllStandardOutput();
        m_written += more;
        const QList<QByteArray> lines = progress::lines(m_line, more);
        for (const QByteArray &line : lines) {
            if (followed)
                follow(line);
        }
    });
    connect(m_process, &QProcess::finished, this,
            [this, command, followed](int code, QProcess::ExitStatus status) {
                // What was written just before it ended.
                const QByteArray last = m_process->readAllStandardOutput();
                const QList<QByteArray> lines = progress::lines(m_line, last);
                for (const QByteArray &line : lines) {
                    if (followed)
                        follow(line);
                }
                const QString output = QString::fromUtf8(m_written + last);
                m_process->deleteLater();
                m_process = nullptr;
                finished(command, status == QProcess::NormalExit && code == 0, output);
            });
    connect(m_process, &QProcess::errorOccurred, this, [this, command](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        m_process->deleteLater();
        m_process = nullptr;
        finished(command, false, {});
    });
    m_process->start(program, arguments);
    if (m_process && command == u"install") {
        m_process->write(password.toUtf8() + '\n');
        m_process->closeWriteChannel();
    }
}

void Updater::finished(const QString &command, bool ok, const QString &output)
{
    const QStringList lines = output.split(u'\n', Qt::SkipEmptyParts);
    const bool begun = m_begun;
    m_begun = false;
    setPercent(-1);

    if (command == u"firefox-check") {
        m_firefox.clear();
        for (const QString &line : lines) {
            if (line.startsWith(u"firefox "))
                m_firefox = line.mid(8).trimmed();
        }
        // Nothing is said of what went wrong: nobody asked.
        m_firefoxState = ok && !m_firefox.isEmpty() ? QStringLiteral("found") : QString();
        emit changed();
        if (m_firefoxState == u"found")
            emit firefoxFound();
        return;
    }
    if (command == u"firefox") {
        if (!ok) {
            const QString words = progress::lastWords(output);
            m_problem = words.isEmpty() ? QStringLiteral("That did not work.") : words;
        }
        m_firefoxState = ok ? QStringLiteral("installed") : QString();
        m_stage.clear();
        emit changed();
        emit firefoxInstalled(ok);
        return;
    }

    if (command == u"flathub-check") {
        for (const QString &line : lines) {
            const QStringList fields = line.split(u'\t');
            const QString ref = fields.first().trimmed();
            const bool app = ref.startsWith(u"app/");
            if (!app && !ref.startsWith(u"runtime/"))
                continue;
            ++m_flathub;
            const QString name = fields.value(1).trimmed();
            const QString shown = name.isEmpty() ? ref.section(u'/', 1, 1) : name;
            if (app && !m_flathubApps.contains(shown))
                m_flathubApps.append(shown);
        }
        if (!ok) {
            m_flathub = 0;
            m_flathubApps.clear();
            m_problem = QStringLiteral("Flathub could not be reached.");
        }
        setState(m_version.isEmpty() && m_debian == 0 && m_flathub == 0 ? QStringLiteral("current")
                                                                         : QStringLiteral("found"));
        return;
    }
    if (command == u"flathub-update") {
        m_begun = begun;
        if (ok) {
            m_installedFlathub = true;
            runFlatpak(QStringLiteral("flathub-unused"),
                       {QStringLiteral("uninstall"), QStringLiteral("--user"), QStringLiteral("--unused"),
                        QStringLiteral("--noninteractive")});
            return;
        }
        m_problem = QStringLiteral("The apps from Flathub could not be updated.");
        done(m_installedAlbatross || m_installedDebian);
        return;
    }
    if (command == u"flathub-unused") {
        // What is left behind takes room, but harms nothing.
        m_begun = begun;
        done(true);
        return;
    }

    if (command == u"install") {
        for (const QString &line : lines) {
            if (line.startsWith(u"installed debian"))
                m_installedDebian = true;
            else if (line.startsWith(u"installed "))
                m_installedAlbatross = true;
        }
    }
    if (!ok) {
        // What is wrong comes last.
        const QString words = progress::lastWords(output);
        m_problem = words.isEmpty() ? QStringLiteral("That did not work.") : words;
        m_stage.clear();
        // After a wrong password one can try again.
        setState(command == u"install" ? QStringLiteral("found") : QString());
        if (begun)
            emit finishedInstalling(false);
        return;
    }
    if (command == u"install") {
        m_begun = begun;
        if (m_flathub > 0)
            installFlathub();
        else
            done(true);
        return;
    }
    for (const QString &line : lines) {
        if (line.startsWith(u"available "))
            m_version = line.mid(10);
        else if (line.startsWith(u"note "))
            m_notes.append(line.mid(5));
        else if (line.startsWith(u"debian "))
            m_debian = line.mid(7).toInt();
        else if (line.startsWith(u"firefox "))
            m_firefox = line.mid(8).trimmed();
        else if (line.startsWith(u"linux "))
            m_linux = line.mid(6).trimmed();
        else if (line.startsWith(u"others "))
            m_others = line.mid(7).toInt();
    }
    // Then Flathub, for the apps the profile has from there.
    if (hasFlathubApps()) {
        runFlatpak(QStringLiteral("flathub-check"),
                   {QStringLiteral("remote-ls"), QStringLiteral("--user"), QStringLiteral("--updates"),
                    QStringLiteral("--columns=ref,name")});
        return;
    }
    setState(m_version.isEmpty() && m_debian == 0 ? QStringLiteral("current")
                                                   : QStringLiteral("found"));
}

void Updater::done(bool ok)
{
    const bool begun = m_begun;
    m_begun = false;
    m_stage.clear();
    setPercent(-1);
    if (ok) {
        // A newer Firefox is in place now.
        if (m_installedDebian && !m_firefox.isEmpty())
            m_firefoxState.clear();
        setState(QStringLiteral("installed"));
    } else {
        setState(QStringLiteral("found"));
    }
    if (begun)
        emit finishedInstalling(ok);
}
