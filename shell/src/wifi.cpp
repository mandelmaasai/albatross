#include "wifi.h"

#include <QHash>
#include <QProcess>

#include <algorithm>

namespace {

// nmcli -t puts colons between the fields, and a backslash before those that
// belong to a name.
QStringList fields(const QString &line)
{
    QStringList result{QString()};
    for (qsizetype i = 0; i < line.size(); ++i) {
        if (line[i] == u'\\' && i + 1 < line.size())
            result.last() += line[++i];
        else if (line[i] == u':')
            result.append(QString());
        else
            result.last() += line[i];
    }
    return result;
}

}

void Wifi::run(const QStringList &arguments, const Done &done, const QString &input)
{
    const QString own = qEnvironmentVariable("ALBATROSS_NMCLI");
    auto *process = new QProcess(this);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    // In English whatever the computer speaks, so that it can be read.
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));
    process->setProcessEnvironment(environment);
    connect(process, &QProcess::finished, this,
            [process, done](int code, QProcess::ExitStatus status) {
                process->deleteLater();
                done(status == QProcess::NormalExit && code == 0,
                     QString::fromUtf8(process->readAllStandardOutput()));
            });
    connect(process, &QProcess::errorOccurred, this, [process, done](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        done(false, {});
    });
    process->start(own.isEmpty() ? QStringLiteral("nmcli") : own, arguments);
    if (!input.isEmpty())
        process->write(input.toUtf8() + '\n');
    process->closeWriteChannel();
}

void Wifi::scan()
{
    if (m_busy)
        return;
    m_busy = true;
    m_problem.clear();
    emit changed();
    run({"-t", "-f", "TYPE,DEVICE,STATE", "device"}, [this](bool ok, const QString &output) {
        m_device.clear();
        bool unmanaged = false;
        const QStringList lines = output.split(u'\n', Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            const QStringList parts = fields(line);
            if (parts.size() > 2 && parts[0] == u"wifi" && m_device.isEmpty()) {
                m_device = parts[1];
                // Debian's installer writes a network it has set up where
                // NetworkManager leaves it alone.
                unmanaged = parts[2] == u"unmanaged";
            }
        }
        m_present = ok && !m_device.isEmpty();
        if (unmanaged) {
            m_problem = QStringLiteral("The wireless network is set up outside Albatross, "
                                       "in /etc/network/interfaces.");
        }
        if (!m_present || unmanaged) {
            m_networks.clear();
            m_busy = false;
            emit changed();
            return;
        }
        list();
    });
}

void Wifi::list()
{
    // The known ones first, which need no password.
    run({"-t", "-f", "NAME,UUID,TYPE", "connection", "show"}, [this](bool, const QString &saved) {
        QStringList known;
        QHash<QString, QString> uuids;
        const QStringList lines = saved.split(u'\n', Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            const QStringList parts = fields(line);
            if (parts.size() > 2 && parts[2] == u"802-11-wireless") {
                known.append(parts[0]);
                uuids.insert(parts[0], parts[1]);
            }
        }
        run({"-t", "-f", "IN-USE,SIGNAL,SECURITY,SSID", "device", "wifi", "list", "--rescan", "yes"},
            [this, known, uuids](bool ok, const QString &output) {
                QList<QVariantMap> found;
                const QStringList rows = output.split(u'\n', Qt::SkipEmptyParts);
                for (const QString &row : rows) {
                    const QStringList parts = fields(row);
                    if (parts.size() < 4 || parts[3].isEmpty())
                        continue;
                    const int signal = parts[1].toInt();
                    const QVariantMap network{
                            {QStringLiteral("name"), parts[3]},
                            {QStringLiteral("signal"), signal},
                            {QStringLiteral("strength"), signal > 66 ? 3 : signal > 33 ? 2 : 1},
                            {QStringLiteral("secured"), !parts[2].isEmpty() && parts[2] != u"--"},
                            {QStringLiteral("active"), parts[0] == u"*"},
                            {QStringLiteral("known"), known.contains(parts[3])},
                            {QStringLiteral("uuid"), uuids.value(parts[3])}};
                    // A network may be sent out from several places.
                    const auto same = std::find_if(found.begin(), found.end(),
                            [&](const QVariantMap &other) { return other["name"] == parts[3]; });
                    if (same == found.end())
                        found.append(network);
                    else if (network["active"].toBool()
                             || (!(*same)["active"].toBool() && signal > (*same)["signal"].toInt()))
                        *same = network;
                }
                std::stable_sort(found.begin(), found.end(),
                        [](const QVariantMap &a, const QVariantMap &b) {
                            if (a["active"].toBool() != b["active"].toBool())
                                return a["active"].toBool();
                            return a["signal"].toInt() > b["signal"].toInt();
                        });
                m_networks.clear();
                for (const QVariantMap &network : std::as_const(found))
                    m_networks.append(network);
                if (!ok)
                    m_problem = QStringLiteral("The networks could not be looked for.");
                m_busy = false;
                emit changed();
            });
    });
}

void Wifi::setOnlySaved(bool onlySaved)
{
    if (m_onlySaved == onlySaved)
        return;
    m_onlySaved = onlySaved;
    emit changed();
}

void Wifi::connectTo(const QString &name, const QString &password)
{
    if (m_busy)
        return;
    bool known = false;
    for (const QVariant &value : std::as_const(m_networks)) {
        const QVariantMap network = value.toMap();
        if (network["name"].toString() == name)
            known = network["known"].toBool();
    }
    if (!known && m_onlySaved) {
        m_problem = QStringLiteral("This profile can only use saved networks. "
                                   "Ask an owner to add this one.");
        emit changed();
        return;
    }
    m_busy = true;
    m_problem.clear();
    emit changed();

    const auto done = [this, name, known, password](bool ok, const QString &) {
        m_busy = false;
        if (ok) {
            emit joined(name, true);
            scan();
            return;
        }
        m_problem = password.isEmpty()
                ? QStringLiteral("Could not connect. Try with the password.")
                : QStringLiteral("Could not connect. Check the password.");
        // Ask for the password from now on.
        for (QVariant &value : m_networks) {
            QVariantMap network = value.toMap();
            if (network["name"].toString() == name) {
                network["known"] = false;
                value = network;
            }
        }
        // A failed first try must not be left behind as a known network.
        if (!known)
            run({"connection", "delete", "id", name}, [](bool, const QString &) {});
        emit changed();
        emit joined(name, false);
    };

    if (known && password.isEmpty())
        run({"connection", "up", "id", name}, done);
    else if (password.isEmpty())
        run({"device", "wifi", "connect", name}, done);
    else
        run({"--ask", "device", "wifi", "connect", name}, done, password);
}

void Wifi::disconnectNow()
{
    if (m_busy || m_device.isEmpty())
        return;
    m_busy = true;
    emit changed();
    run({"device", "disconnect", m_device}, [this](bool ok, const QString &) {
        m_busy = false;
        if (!ok)
            m_problem = QStringLiteral("Could not disconnect.");
        scan();
        emit changed();
    });
}
