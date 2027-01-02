#include "packages.h"

#include "foldermodel.h"
#include "profiles.h"
#include "progress.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QMap>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

#include <memory>

namespace {

// The tests name a program of their own.
QString own() { return qEnvironmentVariable("ALBATROSS_PACKAGES"); }

QString program()
{
    return own().isEmpty() ? QStringLiteral("/usr/libexec/albatross/packages") : own();
}

// Such as gnome-calculator. Anything else is not passed on to a program.
bool isName(const QString &text)
{
    static const QRegularExpression form(QStringLiteral("^[a-z0-9][a-z0-9.+-]+$"));
    return form.match(text).hasMatch();
}

// What an app's .desktop file says about it, from its "Desktop Entry" part.
struct Entry
{
    QString name;
    QString exec;
    QString icon;
    bool hidden = false;
    // A program for the command line, which the desktop starts in a terminal.
    bool terminal = false;
};

// The command of an app, without what the menu would fill in (%f, %U and so on).
QString plainCommand(const QString &exec)
{
    QString command = exec;
    command.remove(QRegularExpression(QStringLiteral("%[a-zA-Z]")));
    command.replace(QStringLiteral("%%"), QStringLiteral("%"));
    return command.simplified();
}

// The program and what it is given, to open a file: the file goes where the
// menu would put one (%f, %F, %u or %U), and last if there is no such place.
QStringList commandWith(const QString &exec, const QString &file)
{
    static const QRegularExpression code(QStringLiteral("%([a-zA-Z%])"));
    QStringList result;
    bool placed = false;
    const QStringList parts = QProcess::splitCommand(exec);
    for (const QString &part : parts) {
        QString filled;
        qsizetype from = 0;
        for (auto found = code.globalMatch(part); found.hasNext();) {
            const QRegularExpressionMatch match = found.next();
            filled += part.mid(from, match.capturedStart() - from);
            from = match.capturedEnd();
            const QChar letter = match.captured(1).at(0);
            if (letter == u'%') {
                filled += u'%';
            } else if (QStringLiteral("fFuU").contains(letter) && !placed) {
                filled += file;
                placed = true;
            }
        }
        filled += part.mid(from);
        if (!filled.isEmpty())
            result.append(filled);
    }
    if (!placed && !result.isEmpty())
        result.append(file);
    return result;
}

Entry readEntry(const QString &path)
{
    Entry entry;
    // Only where the system keeps them.
    if (!path.startsWith(QLatin1String("/usr/share/applications/")) && own().isEmpty())
        return entry;
    QSettings file(path, QSettings::IniFormat);
    file.beginGroup(QStringLiteral("Desktop Entry"));
    entry.name = file.value(QStringLiteral("Name")).toString();
    entry.exec = file.value(QStringLiteral("Exec")).toString();
    entry.icon = file.value(QStringLiteral("Icon")).toString();
    entry.hidden = file.value(QStringLiteral("NoDisplay")).toBool()
            || file.value(QStringLiteral("Type")).toString() != u"Application";
    entry.terminal = file.value(QStringLiteral("Terminal")).toBool();
    // Written for a desktop that has a terminal program: the command is what follows.
    static const QRegularExpression inTerminal(
        QStringLiteral("^(x-terminal-emulator|xterm|gnome-terminal --|konsole|xfce4-terminal)\\s+(-e|-x)?\\s*"));
    const QString command = plainCommand(entry.exec);
    const QRegularExpressionMatch wrapped = inTerminal.match(command);
    if (wrapped.hasMatch()) {
        entry.exec = command.mid(wrapped.capturedLength());
        entry.terminal = true;
    }
    return entry;
}

// The picture of an app, from the system's icons.
QString iconFile(const QString &icon)
{
    if (icon.isEmpty())
        return {};
    if (icon.startsWith(u'/'))
        return QFile::exists(icon) ? QUrl::fromLocalFile(icon).toString() : QString();
    static const QStringList places = {
        QStringLiteral("/usr/share/icons/hicolor/scalable/apps/%1.svg"),
        QStringLiteral("/usr/share/icons/hicolor/256x256/apps/%1.png"),
        QStringLiteral("/usr/share/icons/hicolor/128x128/apps/%1.png"),
        QStringLiteral("/usr/share/icons/hicolor/64x64/apps/%1.png"),
        QStringLiteral("/usr/share/icons/hicolor/48x48/apps/%1.png"),
        QStringLiteral("/usr/share/pixmaps/%1.png"),
        QStringLiteral("/usr/share/pixmaps/%1.svg"),
        QStringLiteral("/usr/share/pixmaps/%1.xpm")};
    // A name is a name, not a way to another folder.
    if (icon.contains(u'/'))
        return {};
    for (const QString &place : places) {
        const QString file = place.arg(icon);
        if (QFile::exists(file))
            return QUrl::fromLocalFile(file).toString();
    }
    // Other themes the computer has, such as Adwaita or the one of KDE: the
    // scalable picture if there is one, and else the largest.
    const QDir themes(QStringLiteral("/usr/share/icons"));
    QString best;
    int bestSize = 0;
    const QStringList names = themes.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &theme : names) {
        const QDir inTheme(themes.filePath(theme));
        const QStringList sizes = inTheme.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &size : sizes) {
            for (const char *kind : {"svg", "png"}) {
                const QString file = inTheme.filePath(size) + QStringLiteral("/apps/") + icon
                        + u'.' + QLatin1String(kind);
                if (!QFile::exists(file))
                    continue;
                const int number = size == u"scalable" ? 100000 : size.section(u'x', 0, 0).toInt();
                if (number > bestSize) {
                    best = file;
                    bestSize = number;
                }
            }
        }
    }
    if (!best.isEmpty())
        return QUrl::fromLocalFile(best).toString();
    return {};
}

// Such as "1.3.4" from "1:1.3.4.258.gc60b10b0946a", and "25.2.3" from
// "4:25.2.3-2+deb13u2": what a user knows the app's version as.
QString shortVersion(const QString &version)
{
    static const QRegularExpression form(
        QStringLiteral("^(?:[0-9]+:)?([0-9]+(?:\\.[0-9]+){0,2})"));
    const QRegularExpressionMatch match = form.match(version);
    return match.hasMatch() ? match.captured(1) : version;
}

QString sizeText(qint64 kib)
{
    if (kib <= 0)
        return {};
    const double megabytes = kib * 1024.0 / 1e6;
    if (megabytes >= 999.5)
        return QStringLiteral("%1 GB").arg(megabytes / 1000, 0, 'f', 1);
    return QStringLiteral("%1 MB").arg(qMax(1, qRound(megabytes)));
}

// What the apps of a collection are all called first, such as "LibreOffice", or
// else the name of its package as words.
QString collectionName(const QStringList &names, const QString &package)
{
    QStringList common = names.value(0).split(u' ', Qt::SkipEmptyParts);
    for (const QString &name : names) {
        const QStringList words = name.split(u' ', Qt::SkipEmptyParts);
        qsizetype same = 0;
        while (same < common.size() && same < words.size() && common.at(same) == words.at(same))
            ++same;
        common = common.mid(0, same);
    }
    if (common.isEmpty()) {
        common = package.split(u'-', Qt::SkipEmptyParts);
        for (QString &word : common)
            word[0] = word.at(0).toUpper();
    }
    return common.join(u' ');
}

// One app of a package: what its .desktop file says.
QVariantMap appOf(const QString &desktop, const QString &fallback)
{
    const Entry entry = desktop.isEmpty() ? Entry() : readEntry(desktop);
    return {
        {QStringLiteral("name"), entry.name.isEmpty() ? fallback : entry.name},
        {QStringLiteral("icon"), iconFile(entry.icon)},
        // An app that does not show itself cannot be opened from the ring.
        {QStringLiteral("desktop"), entry.hidden || entry.exec.isEmpty() ? QString() : desktop},
        // Opened in Albatross's terminal, with this to run.
        {QStringLiteral("command"), entry.terminal ? plainCommand(entry.exec) : QString()}};
}

// A line of "packages list", as the app is shown.
QVariantMap installedApp(const QStringList &fields)
{
    const QString id = fields.at(0);
    // The .desktop files, by the part they belong to: "part:file". For each part
    // the one that is named as it is, and else the first.
    QMap<QString, QString> files;
    for (const QString &field : fields.mid(4)) {
        const qsizetype colon = field.indexOf(u':');
        if (colon < 0)
            continue;
        const QString part = field.left(colon);
        const QString file = field.mid(colon + 1);
        if (!files.contains(part) || QFileInfo(file).completeBaseName() == part)
            files.insert(part, file);
    }
    QVariantList parts;
    QStringList names;
    if (files.size() > 1 && !files.contains(id)) {
        for (auto it = files.cbegin(); it != files.cend(); ++it) {
            const QVariantMap part = appOf(it.value(), it.key());
            if (part.value(QStringLiteral("desktop")).toString().isEmpty())
                continue;
            names.append(part.value(QStringLiteral("name")).toString());
            parts.append(part);
        }
    }
    QVariantMap app;
    if (parts.size() > 1) {
        app = {{QStringLiteral("name"), collectionName(names, id)},
               {QStringLiteral("icon"), parts.first().toMap().value(QStringLiteral("icon"))},
               {QStringLiteral("desktop"), QString()},
               {QStringLiteral("command"), QString()}};
    } else {
        // The package's own window, or the only one it brought.
        app = appOf(files.contains(id) ? files.value(id)
                    : files.isEmpty()  ? QString()
                                       : files.first(), id);
        parts.clear();
    }
    app.insert(QStringLiteral("id"), id);
    app.insert(QStringLiteral("version"), shortVersion(fields.at(1)));
    app.insert(QStringLiteral("size"), sizeText(fields.at(2).toLongLong()));
    app.insert(QStringLiteral("source"), QStringLiteral("debian"));
    app.insert(QStringLiteral("origin"), fields.at(3));
    app.insert(QStringLiteral("parts"), parts);
    return app;
}

}

Packages::Packages(QObject *parent) : QObject(parent)
{
    m_changed.setSingleShot(true);
    m_changed.setInterval(3000);
    connect(&m_changed, &QTimer::timeout, this, [this] {
        // Albatross's own installing and removing looks when it is done.
        if (m_working.isEmpty())
            refresh();
        else
            m_changed.start();
    });
}

void Packages::watch()
{
    // The tests name a folder of their own.
    const QString named = qEnvironmentVariable("ALBATROSS_PACKAGES_WATCH");
    if (named.isEmpty() && !own().isEmpty())
        return;
    const QStringList folders = named.isEmpty()
            ? QStringList{QStringLiteral("/var/lib/dpkg"),
                          QStringLiteral("/usr/share/applications")}
            : QStringList{named};
    if (!m_watcher) {
        m_watcher = new QFileSystemWatcher(this);
        connect(m_watcher, &QFileSystemWatcher::directoryChanged, this,
                [this] { m_changed.start(); });
    }
    for (const QString &folder : folders) {
        if (!m_watcher->directories().contains(folder) && QFile::exists(folder))
            m_watcher->addPath(folder);
    }
}

bool Packages::available() const { return Profiles::system() || !own().isEmpty(); }

void Packages::setProblem(const QString &problem)
{
    if (m_problem == problem)
        return;
    m_problem = problem;
    emit problemChanged();
}

void Packages::setWorking(const QString &what)
{
    m_working = what;
    emit workingChanged();
}

void Packages::setPercent(int percent)
{
    if (m_percent == percent)
        return;
    m_percent = percent;
    emit percentChanged();
}

void Packages::follow(const QByteArray &line)
{
    if (line == "begun") {
        m_begun = true;
        emit workingChanged();
        return;
    }
    const int percent = progress::fromApt(line);
    // Removing is short, and what comes with the app goes one at a time.
    if (percent >= 0 && m_begun && !m_removing)
        setPercent(qMax(m_percent, percent));
}

void Packages::run(const QStringList &arguments, const QByteArray &input, bool asAdministrator,
                   const Done &done, bool followed)
{
    QString command = program();
    QStringList all = arguments;
    // Installing is for the administrator, which sudo lets through for this alone.
    if (asAdministrator && own().isEmpty()) {
        all.prepend(command);
        all.prepend(QStringLiteral("-n"));
        command = QStringLiteral("sudo");
    }
    auto *process = new QProcess(this);
    // What apt says goes on to the journal.
    process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    auto all_of_it = std::make_shared<QByteArray>();
    auto rest = std::make_shared<QByteArray>();
    if (followed) {
        connect(process, &QProcess::readyReadStandardOutput, this, [this, process, all_of_it, rest] {
            const QByteArray more = process->readAllStandardOutput();
            *all_of_it += more;
            const QList<QByteArray> lines = progress::lines(*rest, more);
            for (const QByteArray &line : lines)
                follow(line);
        });
    }
    connect(process, &QProcess::finished, this,
            [this, process, done, followed, all_of_it, rest](int code, QProcess::ExitStatus status) {
                // What was written just before it ended.
                const QByteArray last = process->readAllStandardOutput();
                if (followed) {
                    const QList<QByteArray> lines = progress::lines(*rest, last);
                    for (const QByteArray &line : lines)
                        follow(line);
                }
                const QString output = QString::fromUtf8(*all_of_it + last);
                process->deleteLater();
                done(status == QProcess::NormalExit && code == 0, output);
            });
    connect(process, &QProcess::errorOccurred, this,
            [process, done](QProcess::ProcessError error) {
                if (error != QProcess::FailedToStart)
                    return;
                process->deleteLater();
                done(false, {});
            });
    process->start(command, all);
    if (!input.isEmpty())
        process->write(input);
    process->closeWriteChannel();
}

bool Packages::isInstalled(const QString &name) const
{
    for (const QVariant &app : m_installed) {
        if (app.toMap().value(QStringLiteral("id")).toString() == name)
            return true;
    }
    return false;
}

QVariantList Packages::results() const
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

void Packages::installDictionary(const QString &name, const QString &password)
{
    static const QRegularExpression dictionary(QStringLiteral("^hunspell-[a-z]+(-[a-z]+)*$"));
    if (dictionary.match(name).hasMatch())
        change(QStringLiteral("dictionary"), name, password);
}

void Packages::listDictionaries()
{
    if (!available())
        return;
    run({QStringLiteral("dictionaries")}, {}, false, [this](bool ok, const QString &output) {
        if (!ok)
            return;
        QVariantList list;
        const QStringList lines = output.split(u'\n', Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            const QStringList fields = line.split(u'\t');
            if (fields.size() < 3 || !isName(fields.at(0)))
                continue;
            list.append(QVariantMap{{QStringLiteral("id"), fields.at(0)},
                                    {QStringLiteral("size"), fields.at(1).toLongLong()},
                                    {QStringLiteral("installed"), fields.at(2) == u"installed"}});
        }
        m_dictionaries = list;
        emit dictionariesChanged();
    });
}

void Packages::refresh()
{
    readInstalled({});
}

void Packages::readInstalled(const std::function<void()> &then)
{
    if (!available()) {
        if (then)
            then();
        return;
    }
    watch();
    // Only the latest look counts, should two be on their way.
    const int number = ++m_list;
    run({QStringLiteral("list")}, {}, false, [this, then, number](bool ok, const QString &output) {
        if (ok && number == m_list) {
            QVariantList list;
            const QStringList lines = output.split(u'\n', Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                const QStringList fields = line.split(u'\t');
                if (fields.size() >= 4 && isName(fields.at(0)))
                    list.append(installedApp(fields));
            }
            const bool first = !m_listed;
            m_listed = true;
            if (first || list != m_installed) {
                m_installed = list;
                emit installedChanged();
                emit resultsChanged();
            }
            if (first)
                emit listedChanged();
        }
        if (then)
            then();
    });
}

void Packages::search(const QString &text)
{
    const QString wanted = text.trimmed().toLower().simplified();
    if (wanted.isEmpty() || !available())
        return;
    const int number = ++m_search;
    setProblem({});
    m_searching = true;
    emit searchingChanged();
    run({QStringLiteral("search"), wanted}, {}, false,
        [this, wanted, number](bool ok, const QString &output) {
            if (number != m_search)
                return;
            m_searching = false;
            emit searchingChanged();
            if (!ok) {
                // The program has said what is wrong, on its last line.
                const QStringList lines = output.split(u'\n', Qt::SkipEmptyParts);
                setProblem(lines.isEmpty() ? QStringLiteral("The search did not work.")
                                           : lines.last());
                return;
            }
            QVariantList list;
            const QStringList lines = output.split(u'\n', Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                const QStringList fields = line.split(u'\t');
                if (!isName(fields.at(0)))
                    continue;
                // The third field is a picture from AppStream's data, if there is one.
                const QString picture = fields.size() > 2 ? fields.at(2) : QString();
                list.append(QVariantMap{{QStringLiteral("id"), fields.at(0)},
                                        {QStringLiteral("name"), fields.at(0)},
                                        {QStringLiteral("summary"),
                                         fields.size() > 1 ? fields.at(1) : QString()},
                                        {QStringLiteral("icon"),
                                         picture.startsWith(u'/') && QFile::exists(picture)
                                                 ? QUrl::fromLocalFile(picture).toString()
                                                 : QString()}});
            }
            m_results = list;
            m_searched = wanted;
            emit resultsChanged();
        });
}

void Packages::change(const QString &command, const QString &name, const QString &password)
{
    if (!m_working.isEmpty() || !available())
        return;
    if (command != u"update" && !isName(name))
        return;
    setProblem({});
    const bool lists = command == u"update";
    const QVariantMap app = describe(name);
    m_workingName = app.value(QStringLiteral("name")).toString();
    m_workingIcon = app.value(QStringLiteral("icon")).toString();
    m_removing = command == u"remove";
    m_begun = false;
    setPercent(-1);
    setWorking(lists ? QStringLiteral("lists") : name);
    forgetPassword();
    m_password = password.toUtf8();
    QByteArray input = m_password + '\n';
    if (!lists)
        input += name.toUtf8() + '\n';
    run({command}, input, true, [this](bool ok, const QString &output) {
        if (!ok) {
            // What is wrong comes last.
            const QString words = progress::lastWords(output);
            setProblem(words.isEmpty() ? QStringLiteral("That did not work.") : words);
        }
        readInstalled([this, ok] {
            const QString id = m_working;
            const bool begun = m_begun;
            m_begun = false;
            setPercent(-1);
            setWorking({});
            if (begun)
                emit finished(id, m_workingName, m_workingIcon, m_removing, ok);
            // Installing and removing say when the password has been taken; the lists
            // only by having been updated.
            next(begun || ok);
        });
    }, !lists);
    input.fill('\0');
}

QVariantMap Packages::describe(const QString &name) const
{
    // As it is called where it was chosen from.
    QString shown = name;
    QString icon;
    for (const QVariantList &list : {m_results, m_installed, m_queued}) {
        for (const QVariant &found : list) {
            const QVariantMap app = found.toMap();
            if (app.value(QStringLiteral("id")).toString() != name)
                continue;
            shown = app.value(QStringLiteral("name")).toString();
            icon = app.value(QStringLiteral("icon")).toString();
        }
    }
    return {{QStringLiteral("id"), name}, {QStringLiteral("name"), shown}, {QStringLiteral("icon"), icon}};
}

bool Packages::isQueued(const QString &name) const
{
    for (const QVariant &app : m_queued) {
        if (app.toMap().value(QStringLiteral("id")).toString() == name)
            return true;
    }
    return false;
}

void Packages::forgetPassword()
{
    m_password.fill('\0');
    m_password.clear();
}

void Packages::next(bool passwordTaken)
{
    if (m_queued.isEmpty()) {
        forgetPassword();
        return;
    }
    if (!passwordTaken) {
        // The same password would not do for the rest either: each is told it was not added.
        const QVariantList given = m_queued;
        m_queued.clear();
        forgetPassword();
        emit queuedChanged();
        for (const QVariant &found : given) {
            const QVariantMap app = found.toMap();
            emit finished(app.value(QStringLiteral("id")).toString(),
                          app.value(QStringLiteral("name")).toString(),
                          app.value(QStringLiteral("icon")).toString(), false, false);
        }
        return;
    }
    const QString name = m_queued.takeFirst().toMap().value(QStringLiteral("id")).toString();
    emit queuedChanged();
    const QString password = QString::fromUtf8(m_password);
    change(QStringLiteral("install"), name, password);
}

void Packages::enqueue(const QString &name)
{
    if (m_working.isEmpty() || !isName(name) || name == m_working || isQueued(name)
            || isInstalled(name))
        return;
    m_queued.append(describe(name));
    emit queuedChanged();
}

void Packages::unqueue(const QString &name)
{
    for (qsizetype i = 0; i < m_queued.size(); ++i) {
        if (m_queued.at(i).toMap().value(QStringLiteral("id")).toString() == name) {
            m_queued.removeAt(i);
            emit queuedChanged();
            if (m_queued.isEmpty() && m_working.isEmpty())
                forgetPassword();
            return;
        }
    }
}

void Packages::install(const QString &name, const QString &password)
{
    change(QStringLiteral("install"), name, password);
}

void Packages::remove(const QString &name, const QString &password)
{
    change(QStringLiteral("remove"), name, password);
}

void Packages::updateLists(const QString &password)
{
    change(QStringLiteral("update"), {}, password);
}

void Packages::open(const QString &name, const QString &desktop)
{
    if (isName(name))
        start(name, {}, desktop);
}

bool Packages::openFile(const QString &name, const QString &path, const QString &desktop)
{
    return isName(name) && FolderModel::isUsers(path) && start(name, path, desktop);
}

bool Packages::openLink(const QString &name, const QString &link, const QString &desktop)
{
    const QUrl url(link, QUrl::StrictMode);
    static const QRegularExpression scheme(QStringLiteral("^[a-z][a-z0-9+.-]*$"));
    // Whole, with nothing in it that the command line could split, and not a file.
    if (!isName(name) || !url.isValid() || !scheme.match(url.scheme()).hasMatch()
        || url.scheme() == u"file" || url.toString(QUrl::FullyEncoded) != link)
        return false;
    return start(name, link, desktop);
}

// The tests name a browser of their own, or "none".
QString browserProgram()
{
    const QString named = qEnvironmentVariable("ALBATROSS_BROWSER");
    if (!named.isEmpty())
        return named == u"none" ? QString() : named;
    const QString esr = QStandardPaths::findExecutable(QStringLiteral("firefox-esr"));
    return esr.isEmpty() ? QStandardPaths::findExecutable(QStringLiteral("firefox")) : esr;
}

bool Packages::hasBrowser() const { return !browserProgram().isEmpty(); }

bool Packages::browse(const QString &path)
{
    return hasBrowser() && FolderModel::isUsers(path)
            && QProcess::startDetached(browserProgram(), {path});
}

bool Packages::startBrowser()
{
    return hasBrowser() && QProcess::startDetached(browserProgram(), {});
}

bool Packages::start(const QString &name, const QString &file, const QString &part)
{
    // An app takes a while to show. A second press would start a second one.
    const QString what = name + u'\n' + part + u'\n' + file;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (what == m_opened && now - m_openedAt < 4000)
        return true;
    for (const QVariant &found : std::as_const(m_installed)) {
        const QVariantMap app = found.toMap();
        if (app.value(QStringLiteral("id")).toString() != name)
            continue;
        // A part is started only if the package has it.
        QString desktop = app.value(QStringLiteral("desktop")).toString();
        if (!part.isEmpty() && part != desktop) {
            desktop.clear();
            const QVariantList parts = app.value(QStringLiteral("parts")).toList();
            for (const QVariant &one : parts) {
                if (one.toMap().value(QStringLiteral("desktop")).toString() == part)
                    desktop = part;
            }
        }
        if (desktop.isEmpty())
            return false;
        const Entry entry = readEntry(desktop);
        QStringList parts = file.isEmpty() ? QProcess::splitCommand(plainCommand(entry.exec))
                                           : commandWith(entry.exec, file);
        if (parts.isEmpty())
            return false;
        m_opened = what;
        m_openedAt = now;
        setProblem({});
        const QString first = parts.takeFirst();
        if (!QProcess::startDetached(first, parts)) {
            setProblem(QStringLiteral("“%1” could not be started.").arg(first));
            return false;
        }
        // One for the command line is opened in Albatross, not in a window.
        if (!entry.terminal)
            emit opened(name);
        return true;
    }
    return false;
}
