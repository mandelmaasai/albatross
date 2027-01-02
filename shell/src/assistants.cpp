#include "assistants.h"
#include "progress.h"

#include <QClipboard>
#include <QFile>
#include <QGuiApplication>
#include <QMimeData>
#include <QProcess>
#include <QSysInfo>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextList>
#include <QUrl>

#include <memory>

namespace {

// The tests name a program of their own, which is run without sudo.
QString own() { return qEnvironmentVariable("ALBATROSS_ASSISTANTS"); }

QString program()
{
    return own().isEmpty() ? QStringLiteral("/usr/libexec/albatross/assistants") : own();
}

bool known(const QString &key)
{
    return key == u"claude" || key == u"chatgpt";
}

// A question longer than this is cut, so that the link stays one that the apps
// take: a few pages of text.
constexpr qsizetype longest = 6000;

} // namespace

Assistants::Assistants(QObject *parent)
    : QObject(parent)
{
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        connect(clipboard, &QClipboard::dataChanged, this, &Assistants::copiedChanged);
}

QString Assistants::copied() const
{
    const QClipboard *clipboard = QGuiApplication::clipboard();
    return clipboard ? clipboard->text() : QString();
}

QString Assistants::readable() const
{
    const QClipboard *clipboard = QGuiApplication::clipboard();
    const QMimeData *mime = clipboard ? clipboard->mimeData() : nullptr;
    if (!mime)
        return {};
    // Copied as it is seen: its text is already without marks.
    if (mime->hasHtml())
        return mime->text().trimmed();
    QTextDocument answer;
    answer.setMarkdown(mime->text().trimmed(), QTextDocument::MarkdownDialectGitHub);
    QStringList lines;
    for (QTextBlock block = answer.begin(); block.isValid(); block = block.next())
        lines.append((block.textList() ? QStringLiteral("\u2022 ") : QString()) + block.text());
    return lines.join(u'\n').trimmed();
}

bool Assistants::available() const
{
    const QString set = qEnvironmentVariable("ALBATROSS_ARCH");
    const QString processor = set.isEmpty() ? QSysInfo::currentCpuArchitecture() : set;
    return (processor == u"x86_64" || processor == u"arm64") && QFile::exists(program());
}

QString Assistants::package(const QString &key)
{
    if (key == u"claude")
        return QStringLiteral("claude-desktop");
    if (key == u"chatgpt")
        return QStringLiteral("chatgpt");
    return {};
}

QString Assistants::link(const QString &key, const QString &question)
{
    const QByteArray asked = QUrl::toPercentEncoding(question.trimmed().left(longest));
    // Each app's own link for a new chat, which fills in the question and waits.
    // ChatGPT's web address would open in a browser of its own inside the app,
    // signed out, and send the question at once.
    if (key == u"claude")
        return QStringLiteral("claude://claude.ai/new?q=") + QString::fromLatin1(asked);
    if (key == u"chatgpt")
        return QStringLiteral("codex://threads/new?prompt=") + QString::fromLatin1(asked);
    return {};
}

void Assistants::setProblem(const QString &problem)
{
    if (m_problem == problem)
        return;
    m_problem = problem;
    emit problemChanged();
}

void Assistants::setPercent(int percent)
{
    if (m_percent == percent)
        return;
    m_percent = percent;
    emit percentChanged();
}

void Assistants::follow(const QByteArray &line)
{
    if (line == "begun") {
        m_begun = true;
        emit workingChanged();
        return;
    }
    const int fromApt = progress::fromApt(line);
    if (fromApt >= 0 && m_begun)
        setPercent(qMax(m_percent, fromApt));
}

void Assistants::install(const QString &key, const QString &password)
{
    change(QStringLiteral("install"), key, password);
}

void Assistants::remove(const QString &key, const QString &password)
{
    change(QStringLiteral("remove"), key, password);
}

void Assistants::change(const QString &command, const QString &key, const QString &password)
{
    if (!m_working.isEmpty() || !known(key) || password.isEmpty() || !available())
        return;
    setProblem({});
    setPercent(-1);
    m_begun = false;
    m_working = key;
    m_removing = command == u"remove";
    emit workingChanged();

    QString run = program();
    QStringList arguments = {command, key};
    // What is done as administrator, which sudo lets through for this alone.
    if (own().isEmpty()) {
        arguments.prepend(run);
        arguments.prepend(QStringLiteral("-n"));
        run = QStringLiteral("sudo");
    }
    auto *process = new QProcess(this);
    // What apt says goes on to the journal.
    process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    auto all = std::make_shared<QByteArray>();
    auto rest = std::make_shared<QByteArray>();
    const auto read = [this, process, all, rest] {
        const QByteArray more = process->readAllStandardOutput();
        *all += more;
        for (const QByteArray &line : progress::lines(*rest, more))
            follow(line);
    };
    const Done done = [this, key, command](int code, const QString &output) {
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
        if (begun)
            emit finished(key, command == u"remove", ok);
    };
    connect(process, &QProcess::readyReadStandardOutput, this, read);
    connect(process, &QProcess::finished, this,
            [process, all, read, done](int code, QProcess::ExitStatus status) {
                read();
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
    QByteArray input = password.toUtf8() + '\n';
    process->write(input);
    process->closeWriteChannel();
    input.fill('\0');
}
