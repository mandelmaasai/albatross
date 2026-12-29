#include "firewall.h"

#include "machine.h"
#include "profiles.h"

#include <QFile>
#include <QProcess>
#include <QRegularExpression>

#include <algorithm>

namespace {

// The tests name a program of their own.
QString own() { return qEnvironmentVariable("ALBATROSS_FIREWALL"); }

// There is a limit in the program too.
constexpr int most = 100;

// The first line of a file of rules that only let through (distro/package/firewall).
constexpr auto marker = "# allow-only";

QVariantMap rule(const QString &direction, const QString &protocol, const QString &port,
                 const QString &from, const QString &name)
{
    return {{QStringLiteral("direction"), direction},
            {QStringLiteral("protocol"), protocol},
            {QStringLiteral("port"), port},
            {QStringLiteral("from"), from},
            {QStringLiteral("name"), name}};
}

QVariantMap everything()
{
    return rule(QStringLiteral("out"), QStringLiteral("all"), QStringLiteral("all"),
                QStringLiteral("any"), QStringLiteral("Allow all outgoing traffic"));
}

bool isEverything(const QVariant &rule)
{
    const QVariantMap map = rule.toMap();
    return map.value(QStringLiteral("direction")) == QLatin1String("out")
           && map.value(QStringLiteral("protocol")) == QLatin1String("all");
}

QString line(const QVariantMap &rule)
{
    QString name = rule.value(QStringLiteral("name")).toString().simplified();
    return rule.value(QStringLiteral("direction")).toString() + u' '
           + rule.value(QStringLiteral("protocol")).toString() + u' '
           + rule.value(QStringLiteral("port")).toString() + u' '
           + rule.value(QStringLiteral("from")).toString() + u' ' + name;
}

} // namespace

Firewall::Firewall(QObject *parent)
    : QObject(parent)
{
}

bool Firewall::available() const { return Profiles::system() || !own().isEmpty(); }

QString Firewall::rulesFile()
{
    const QString own = qEnvironmentVariable("ALBATROSS_FIREWALL_RULES");
    return own.isEmpty() ? QStringLiteral("/etc/albatross/firewall") : own;
}

QString Firewall::trustedFile()
{
    const QString own = qEnvironmentVariable("ALBATROSS_FIREWALL_TRUSTED");
    return own.isEmpty() ? QStringLiteral("/etc/albatross/trusted-networks") : own;
}

bool Firewall::goodPort(const QString &port)
{
    static const QRegularExpression shape(QStringLiteral("^([1-9][0-9]{0,4})(?:-([1-9][0-9]{0,4}))?$"));
    const QRegularExpressionMatch match = shape.match(port);
    if (!match.hasMatch())
        return false;
    const int from = match.captured(1).toInt();
    const int to = match.captured(2).isEmpty() ? from : match.captured(2).toInt();
    return from <= 65535 && to <= 65535 && (match.captured(2).isEmpty() || from < to);
}

void Firewall::refresh()
{
    QString state;
    if (!own().isEmpty()) {
        QProcess process;
        process.start(own(), {QStringLiteral("state")});
        if (process.waitForFinished(2000))
            state = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    } else if (available()) {
        state = Machine::firewall();
    }
    QVariantList rules;
    QStringList dropped;
    QFile file(rulesFile());
    bool allowOnly = false;
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        bool first = true;
        while (!file.atEnd()) {
            const QString text = QString::fromUtf8(file.readLine()).trimmed();
            if (first)
                allowOnly = text == QLatin1String(marker);
            first = false;
            const QStringList words = text.split(u' ', Qt::SkipEmptyParts);
            if (words.size() < 5)
                continue;
            const QString name = words.mid(4).join(u' ');
            // From before rules only let through: one going out stopped a port.
            if (!allowOnly && words.at(0) == QLatin1String("out")) {
                dropped << name;
                continue;
            }
            // The rule that lets all out goes by its name of today, also where it
            // was written as "Everything going out" (0.8.3.4.7).
            if (words.at(0) == QLatin1String("out") && words.at(1) == QLatin1String("all")) {
                rules << everything();
                continue;
            }
            rules << rule(words.at(0), words.at(1), words.at(2), words.at(3), name);
        }
    }
    // Everything is let out until the owner removes the rule that does it.
    if (!allowOnly)
        rules.prepend(everything());
    QVariantList trusted;
    QFile kept(trustedFile());
    if (kept.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!kept.atEnd()) {
            const QString text = QString::fromUtf8(kept.readLine()).trimmed();
            const qsizetype space = text.indexOf(u' ');
            if (text.isEmpty())
                continue;
            trusted << QVariantMap{{QStringLiteral("uuid"), space < 0 ? text : text.left(space)},
                                   {QStringLiteral("name"), space < 0 ? QString() : text.mid(space + 1)}};
        }
    }
    m_state = state;
    m_rules = rules;
    m_dropped = dropped;
    m_trusted = trusted;
    emit changed();
}

namespace {
// A rule as it is kept: going out is from anywhere, and a rule without a name is named
// after its port.
QVariantMap made(const QString &direction, const QString &protocol, const QString &port,
                 const QString &from, const QString &name)
{
    return rule(direction, protocol, port,
                direction == QLatin1String("out") ? QStringLiteral("any") : from,
                name.simplified().isEmpty() ? QStringLiteral("Port ") + port : name.simplified());
}
}

void Firewall::add(const QString &direction, const QString &protocol, const QString &port,
                   const QString &from, const QString &name, const QString &password)
{
    if (!goodPort(port)) {
        emit failed(QStringLiteral("Write a port from 1 to 65535, or two with a dash between."));
        return;
    }
    if (m_rules.size() >= most) {
        emit failed(QStringLiteral("There can be at most %1 rules.").arg(most));
        return;
    }
    QVariantList rules = m_rules;
    rules << made(direction, protocol, port, from, name);
    save(rules, password);
}

void Firewall::change(int index, const QString &direction, const QString &protocol,
                      const QString &port, const QString &from, const QString &name,
                      const QString &password)
{
    if (index < 0 || index >= m_rules.size() || isEverything(m_rules.at(index)))
        return;
    if (!goodPort(port)) {
        emit failed(QStringLiteral("Write a port from 1 to 65535, or two with a dash between."));
        return;
    }
    QVariantList rules = m_rules;
    rules[index] = made(direction, protocol, port, from, name);
    save(rules, password);
}

void Firewall::remove(int index, const QString &password)
{
    if (index < 0 || index >= m_rules.size())
        return;
    QVariantList rules = m_rules;
    rules.removeAt(index);
    save(rules, password);
}

bool Firewall::everythingOut() const
{
    return std::any_of(m_rules.cbegin(), m_rules.cend(), isEverything);
}

void Firewall::removeEverything(int index, bool web, const QString &password)
{
    if (index < 0 || index >= m_rules.size() || !isEverything(m_rules.at(index)))
        return;
    QVariantList rules = m_rules;
    rules.removeAt(index);
    if (web) {
        const auto has = [&rules](const char *protocol, const char *port) {
            return std::any_of(rules.cbegin(), rules.cend(), [&](const QVariant &kept) {
                const QVariantMap map = kept.toMap();
                return map.value(QStringLiteral("direction")) == QLatin1String("out")
                       && map.value(QStringLiteral("protocol")) == QLatin1String(protocol)
                       && map.value(QStringLiteral("port")) == QLatin1String(port);
            });
        };
        if (!has("tcp", "80"))
            rules << made(QStringLiteral("out"), QStringLiteral("tcp"), QStringLiteral("80"),
                          QStringLiteral("any"), QStringLiteral("Web (HTTP)"));
        if (!has("both", "443"))
            rules << made(QStringLiteral("out"), QStringLiteral("both"), QStringLiteral("443"),
                          QStringLiteral("any"), QStringLiteral("Web (HTTPS)"));
    }
    if (rules.size() > most) {
        emit failed(QStringLiteral("There can be at most %1 rules.").arg(most));
        return;
    }
    save(rules, password);
}

void Firewall::letEverythingOut(const QString &password)
{
    if (everythingOut())
        return;
    if (m_rules.size() >= most) {
        emit failed(QStringLiteral("There can be at most %1 rules.").arg(most));
        return;
    }
    QVariantList rules = m_rules;
    rules.prepend(everything());
    save(rules, password);
}

void Firewall::save(const QVariantList &rules, const QString &password)
{
    QByteArray input = password.toUtf8() + '\n';
    for (const QVariant &rule : rules)
        input += line(rule.toMap()).toUtf8() + '\n';
    run(QStringLiteral("set"), input);
}

void Firewall::trust(const QString &uuid, const QString &name, const QString &password)
{
    run(QStringLiteral("trust"), password.toUtf8() + '\n' + uuid.toUtf8() + ' '
                                     + name.simplified().toUtf8() + '\n');
}

void Firewall::distrust(const QString &uuid)
{
    run(QStringLiteral("distrust"), uuid.toUtf8() + '\n');
}

bool Firewall::isTrusted(const QString &uuid) const
{
    if (uuid.isEmpty())
        return false;
    return std::any_of(m_trusted.cbegin(), m_trusted.cend(), [&uuid](const QVariant &network) {
        return network.toMap().value(QStringLiteral("uuid")).toString() == uuid;
    });
}

void Firewall::turn(bool on, const QString &password)
{
    if (on)
        run(QStringLiteral("on"));
    else
        run(QStringLiteral("off"), password.toUtf8() + '\n');
}

void Firewall::run(const QString &command, const QByteArray &input)
{
    // Said, so that the window that waits for an answer gets one.
    if (!available()) {
        emit failed(QStringLiteral("This works in the installed Albatross."));
        return;
    }
    if (m_busy) {
        emit failed(QStringLiteral("Another change is being made. Try again in a moment."));
        return;
    }
    QString program = own().isEmpty() ? QStringLiteral("/usr/libexec/albatross/firewall") : own();
    QStringList arguments{command};
    if (own().isEmpty()) {
        arguments.prepend(program);
        arguments.prepend(QStringLiteral("-n"));
        program = QStringLiteral("sudo");
    }
    m_busy = true;
    emit changed();
    auto *process = new QProcess(this);
    process->setProcessChannelMode(QProcess::MergedChannels);
    connect(process, &QProcess::finished, this, [this, process](int code, QProcess::ExitStatus status) {
        const QStringList said = QString::fromUtf8(process->readAll()).split(u'\n', Qt::SkipEmptyParts);
        process->deleteLater();
        m_busy = false;
        refresh();
        if (status != QProcess::NormalExit || code != 0)
            emit failed(said.isEmpty() ? QStringLiteral("That could not be changed.") : said.last().trimmed());
        else
            emit done();
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        m_busy = false;
        refresh();
        emit failed(QStringLiteral("That could not be changed."));
    });
    process->start(program, arguments);
    process->write(input);
    process->closeWriteChannel();
}
