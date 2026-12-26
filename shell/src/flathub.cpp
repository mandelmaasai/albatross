#include "flathub.h"
#include "foldermodel.h"
#include "progress.h"

#include <QCoreApplication>

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSysInfo>
#include <QUrl>

#include <memory>

namespace {

// The tests name a program of their own.
QString program()
{
    const QString own = qEnvironmentVariable("ALBATROSS_FLATPAK");
    return own.isEmpty() ? QStandardPaths::findExecutable(QStringLiteral("flatpak")) : own;
}

// Albatross's own installer, which says how far it has come. Without it, and in
// the tests, flatpak does the work and that is not known.
QString installer()
{
    const QString own = qEnvironmentVariable("ALBATROSS_FLATPAK_INSTALL");
    if (!own.isEmpty())
        return own;
    if (!qEnvironmentVariable("ALBATROSS_FLATPAK").isEmpty())
        return {};
    const QString beside = QCoreApplication::applicationDirPath()
            + QLatin1String("/albatross-flatpak");
    return QFile::exists(beside) ? beside : QString();
}

// What the installer ends with if it did not get as far as fetching anything.
constexpr int notBegun = 3;

// Such as org.gnome.TextEditor. Anything else is not passed on to a program.
bool isId(const QString &text)
{
    static const QRegularExpression form(
        QStringLiteral("^[A-Za-z0-9_][A-Za-z0-9_-]*(\\.[A-Za-z0-9_-]+)+$"));
    return form.match(text).hasMatch();
}

// The picture of an app: the one it put in place itself when installed, or else
// the one that comes with Flathub's catalogue if that has been fetched.
QString iconOf(const QString &id)
{
    const QString icons = QDir::homePath()
            + QStringLiteral("/.local/share/flatpak/exports/share/icons/hicolor/");
    const QStringList own = {QStringLiteral("scalable/apps/") + id + QStringLiteral(".svg"),
                             QStringLiteral("256x256/apps/") + id + QStringLiteral(".png"),
                             QStringLiteral("128x128/apps/") + id + QStringLiteral(".png"),
                             QStringLiteral("64x64/apps/") + id + QStringLiteral(".png"),
                             QStringLiteral("48x48/apps/") + id + QStringLiteral(".png")};
    for (const QString &name : own) {
        if (QFile::exists(icons + name))
            return QUrl::fromLocalFile(icons + name).toString();
    }
    const QDir catalogue(QDir::homePath()
                         + QStringLiteral("/.local/share/flatpak/appstream/flathub"));
    const QStringList architectures = catalogue.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &architecture : architectures) {
        const QString file = catalogue.filePath(architecture)
                + QStringLiteral("/active/icons/64x64/") + id + QStringLiteral(".png");
        if (QFile::exists(file))
            return QUrl::fromLocalFile(file).toString();
    }
    return QString();
}

// The lines of a table that flatpak has written, with their columns. Lines
// without an app first, such as "No matches found", are left out.
QList<QStringList> rows(const QString &output, int columns)
{
    QList<QStringList> result;
    const QStringList lines = output.split(u'\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        QStringList fields = line.split(u'\t');
        if (fields.size() < 2 || !isId(fields.first()))
            continue;
        while (fields.size() < columns)
            fields.append(QString());
        result.append(fields);
    }
    return result;
}

} // namespace

bool Flathub::available() const { return !program().isEmpty(); }

bool Flathub::steamRuns() const
{
    // The tests say which kind of processor the computer has.
    const QString own = qEnvironmentVariable("ALBATROSS_ARCH");
    const QString processor = own.isEmpty() ? QSysInfo::currentCpuArchitecture() : own;
    return available() && processor == QStringLiteral("x86_64");
}

void Flathub::setProblem(const QString &problem)
{
    if (m_problem == problem)
        return;
    m_problem = problem;
    emit problemChanged();
}

void Flathub::setPercent(int percent)
{
    if (m_percent == percent)
        return;
    m_percent = percent;
    emit percentChanged();
}

QVariantMap Flathub::describe(const QString &id) const
{
    // As it is called where it was chosen from, or else the last part of its id.
    QString name = id.section(u'.', -1);
    QString icon = iconOf(id);
    for (const QVariantList &list : {m_results, m_installed, m_queued}) {
        for (const QVariant &found : list) {
            const QVariantMap app = found.toMap();
            if (app.value(QStringLiteral("id")).toString() != id)
                continue;
            name = app.value(QStringLiteral("name")).toString();
            icon = app.value(QStringLiteral("icon")).toString();
        }
    }
    return {{QStringLiteral("id"), id}, {QStringLiteral("name"), name}, {QStringLiteral("icon"), icon}};
}

bool Flathub::isQueued(const QString &id) const
{
    for (const QVariant &app : m_queued) {
        if (app.toMap().value(QStringLiteral("id")).toString() == id)
            return true;
    }
    return false;
}

void Flathub::begin(const QString &id, bool removing)
{
    const QVariantMap app = describe(id);
    m_working = id;
    m_workingName = app.value(QStringLiteral("name")).toString();
    m_workingIcon = app.value(QStringLiteral("icon")).toString();
    m_removing = removing;
    setPercent(-1);
    emit workingChanged();
}

void Flathub::end(bool ok)
{
    // The icon that is shown while it is done must not go before the app's own
    // is there.
    readInstalled([this, ok] {
        const QString id = m_working;
        const QString name = m_workingName;
        const QString icon = m_workingIcon;
        const bool removed = m_removing;
        m_working.clear();
        setPercent(-1);
        emit workingChanged();
        emit finished(id, name, icon, removed, ok);
        // Whether it worked or not, the next one's turn.
        next();
    });
}

void Flathub::next()
{
    if (!m_working.isEmpty() || m_queued.isEmpty())
        return;
    const QString id = m_queued.takeFirst().toMap().value(QStringLiteral("id")).toString();
    emit queuedChanged();
    install(id);
}

void Flathub::unqueue(const QString &id)
{
    for (qsizetype i = 0; i < m_queued.size(); ++i) {
        if (m_queued.at(i).toMap().value(QStringLiteral("id")).toString() == id) {
            m_queued.removeAt(i);
            emit queuedChanged();
            return;
        }
    }
}

void Flathub::setSearching(bool searching)
{
    m_searching = searching;
    emit searchingChanged();
}

void Flathub::run(const QStringList &arguments, const Done &done, const QString &with)
{
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this,
            [this, process, done](int code, QProcess::ExitStatus status) {
                const bool ok = status == QProcess::NormalExit && code == 0;
                const QString output = QString::fromUtf8(process->readAllStandardOutput());
                if (!ok) {
                    const QStringList lines = QString::fromUtf8(process->readAllStandardError())
                                                      .split(u'\n', Qt::SkipEmptyParts);
                    // What is wrong comes last.
                    setProblem(lines.isEmpty() ? QStringLiteral("That did not work.")
                                               : lines.last());
                }
                process->deleteLater();
                done(ok, output);
            });
    connect(process, &QProcess::errorOccurred, this,
            [this, process, done](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart)
                    return;
                setProblem(QStringLiteral("Flatpak could not be started."));
                process->deleteLater();
                done(false, {});
            });
    process->start(with.isEmpty() ? program() : with, arguments);
}

void Flathub::shutIn(const std::function<void()> &then, const std::function<void()> &otherwise)
{
    // The folder has to be there to be let in to.
    FolderModel::documentArea();
    run({QStringLiteral("override"), QStringLiteral("--user"),
         // Forgets every file and folder the app has asked for.
         QStringLiteral("--nofilesystem=host:reset"), QStringLiteral("--filesystem=~/Albatross"),
         // The ways out: talking to anything on the user's bus or the
         // system's, and having programs run outside.
         QStringLiteral("--nosocket=session-bus"), QStringLiteral("--nosocket=system-bus"),
         QStringLiteral("--no-talk-name=org.freedesktop.Flatpak"),
         QStringLiteral("--no-talk-name=org.freedesktop.systemd1")},
        [then, otherwise](bool ok, const QString &) {
            if (ok)
                then();
            else if (otherwise)
                otherwise();
        });
}

void Flathub::connectFirst(const std::function<void()> &then,
                           const std::function<void()> &otherwise)
{
    if (m_connected) {
        shutIn(then, otherwise);
        return;
    }
    run({QStringLiteral("remote-add"), QStringLiteral("--user"), QStringLiteral("--if-not-exists"),
         QStringLiteral("flathub"),
         QStringLiteral("https://dl.flathub.org/repo/flathub.flatpakrepo")},
        [this, then, otherwise](bool ok, const QString &) {
            if (ok) {
                m_connected = true;
                shutIn(then, otherwise);
            } else {
                otherwise();
            }
        });
}

bool Flathub::isInstalled(const QString &id) const
{
    for (const QVariant &app : m_installed) {
        if (app.toMap().value(QStringLiteral("id")).toString() == id)
            return true;
    }
    return false;
}

QVariantList Flathub::results() const
{
    QVariantList list;
    for (const QVariant &found : m_results) {
        QVariantMap app = found.toMap();
        app.insert(QStringLiteral("installed"),
                   isInstalled(app.value(QStringLiteral("id")).toString()));
        list.append(app);
    }
    return list;
}

void Flathub::refresh()
{
    readInstalled({});
}

void Flathub::readInstalled(const std::function<void()> &then)
{
    if (!available()) {
        if (then)
            then();
        return;
    }
    run({QStringLiteral("list"), QStringLiteral("--user"), QStringLiteral("--app"),
         QStringLiteral("--columns=application,name,version,size")},
        [this, then](bool ok, const QString &output) {
            if (!ok) {
                if (then)
                    then();
                return;
            }
            QVariantList list;
            const QList<QStringList> found = rows(output, 4);
            for (const QStringList &fields : found) {
                list.append(QVariantMap{{QStringLiteral("id"), fields.at(0)},
                                        {QStringLiteral("name"), fields.at(1)},
                                        {QStringLiteral("icon"), iconOf(fields.at(0))},
                                        {QStringLiteral("version"), fields.at(2)},
                                        {QStringLiteral("size"), fields.at(3)}});
            }
            m_installed = list;
            emit installedChanged();
            emit resultsChanged();
            if (then)
                then();
        });
}

void Flathub::search(const QString &text)
{
    // flatpak would read a leading - as one of its own options.
    QString wanted = text.trimmed();
    while (wanted.startsWith(u'-'))
        wanted.remove(0, 1);
    if (wanted.isEmpty() || !available())
        return;

    const int number = ++m_search;
    setProblem({});
    setSearching(true);
    const auto failed = [this, number] {
        if (number == m_search)
            setSearching(false);
    };
    connectFirst([this, wanted, number, failed] {
        run({QStringLiteral("search"), QStringLiteral("--user"),
             QStringLiteral("--columns=application,name,description"), wanted},
            [this, wanted, number, failed](bool ok, const QString &output) {
                if (number != m_search)
                    return;
                if (!ok) {
                    failed();
                    return;
                }
                QVariantList list;
                QStringList seen;
                const QList<QStringList> found = rows(output, 3);
                for (const QStringList &fields : found) {
                    // An app can be listed once for each of its branches.
                    if (seen.contains(fields.at(0)) || list.size() >= 100)
                        continue;
                    seen.append(fields.at(0));
                    list.append(QVariantMap{{QStringLiteral("id"), fields.at(0)},
                                            {QStringLiteral("name"), fields.at(1)},
                                            {QStringLiteral("icon"), iconOf(fields.at(0))},
                                            {QStringLiteral("summary"), fields.at(2)}});
                }
                m_results = list;
                m_searched = wanted;
                setSearching(false);
                emit resultsChanged();
            });
    }, failed);
}

void Flathub::install(const QString &id)
{
    if (!isId(id) || !available() || id == m_working || isQueued(id))
        return;
    if (!m_working.isEmpty()) {
        if (!isInstalled(id)) {
            m_queued.append(describe(id));
            emit queuedChanged();
        }
        return;
    }
    setProblem({});
    begin(id, false);
    connectFirst([this, id] {
        const QString own = installer();
        if (own.isEmpty()) {
            installWithFlatpak(id);
            return;
        }
        auto *process = new QProcess(this);
        // The last of what it says is wrong is shown.
        auto rest = std::make_shared<QByteArray>();
        connect(process, &QProcess::readyReadStandardOutput, this, [this, process, rest] {
            const QList<QByteArray> lines = progress::lines(*rest, process->readAllStandardOutput());
            for (const QByteArray &line : lines) {
                const int percent = progress::own(line);
                if (percent >= 0)
                    setPercent(qMax(m_percent, percent));
            }
        });
        connect(process, &QProcess::finished, this,
                [this, process, id](int code, QProcess::ExitStatus status) {
                    const QStringList lines = QString::fromUtf8(process->readAllStandardError())
                                                      .split(u'\n', Qt::SkipEmptyParts);
                    process->deleteLater();
                    const bool ok = status == QProcess::NormalExit && code == 0;
                    if (status == QProcess::NormalExit && code == notBegun) {
                        installWithFlatpak(id);
                        return;
                    }
                    if (!ok)
                        setProblem(lines.isEmpty() ? QStringLiteral("That did not work.")
                                                   : lines.last());
                    end(ok);
                });
        connect(process, &QProcess::errorOccurred, this,
                [this, process, id](QProcess::ProcessError error) {
                    if (error != QProcess::FailedToStart)
                        return;
                    process->deleteLater();
                    installWithFlatpak(id);
                });
        process->start(own, {id});
    }, [this] { end(false); });
}

void Flathub::installWithFlatpak(const QString &id)
{
    run({QStringLiteral("install"), QStringLiteral("--user"), QStringLiteral("--noninteractive"),
         QStringLiteral("flathub"), id},
        [this](bool ok, const QString &) { end(ok); });
}

void Flathub::remove(const QString &id)
{
    if (!m_working.isEmpty() || !isId(id) || !available())
        return;
    setProblem({});
    begin(id, true);
    run({QStringLiteral("uninstall"), QStringLiteral("--user"), QStringLiteral("--noninteractive"),
         id},
        [this, id](bool ok, const QString &) {
            if (!ok) {
                end(false);
                return;
            }
            // Also what only that app needed, which can be large.
            run({QStringLiteral("uninstall"), QStringLiteral("--user"),
                 QStringLiteral("--noninteractive"), QStringLiteral("--unused")},
                [this, id](bool, const QString &) {
                    // What the app saved to be quick, and its temporary files, are of no use
                    // when it is gone. Its settings and what it was given to keep stay, so
                    // that they are there if it comes back.
                    const QString left = QDir::homePath() + QStringLiteral("/.var/app/") + id;
                    for (const QString &part : {QStringLiteral("/cache"), QStringLiteral("/tmp")})
                        QDir(left + part).removeRecursively();
                    end(true);
                });
        });
}

void Flathub::open(const QString &id)
{
    if (isId(id) && available())
        start(id, {});
}

bool Flathub::openFile(const QString &id, const QString &path)
{
    if (!isId(id) || !available() || !FolderModel::isUsers(path))
        return false;
    start(id, path);
    return true;
}

void Flathub::start(const QString &id, const QString &file)
{
    // An app takes a while to show. A second press would start a second one.
    const QString what = id + u'\n' + file;
    if (what == m_opened && m_sinceOpened.isValid() && m_sinceOpened.elapsed() < 4000)
        return;
    m_opened = what;
    m_sinceOpened.start();
    setProblem({});
    emit opened(id);
    shutIn([id, file] {
        QStringList arguments{QStringLiteral("run"), QStringLiteral("--user"), id};
        // The app reaches the document area, where the file is.
        if (!file.isEmpty())
            arguments.append(file);
        QProcess::startDetached(program(), arguments);
    });
}
