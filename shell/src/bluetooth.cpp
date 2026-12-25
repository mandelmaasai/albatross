#include "bluetooth.h"

#include <QProcess>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>
#include <utility>

namespace {

// bluetoothctl may colour what it writes, and mark it for its line editor.
QString plain(QString output)
{
    static const QRegularExpression colour(QStringLiteral("\x1b\\[[0-9;]*[A-Za-z]|[\x01\x02]"));
    return output.remove(colour);
}

// A device that does not tell its name is shown by its address, with dashes.
bool nameless(const QString &name)
{
    static const QRegularExpression address(QStringLiteral("^([0-9A-Fa-f]{2}[-:]){5}[0-9A-Fa-f]{2}$"));
    return name.isEmpty() || address.match(name).hasMatch();
}

bool failed(bool ok, const QString &output)
{
    return !ok || output.contains(QLatin1String("Failed")) || output.contains(QLatin1String("not available"));
}

}

Bluetooth::Bluetooth(QObject *parent) : QObject(parent)
{
    m_watch.setInterval(4000);
    connect(&m_watch, &QTimer::timeout, this, &Bluetooth::refresh);
    m_look.setInterval(2000);
    connect(&m_look, &QTimer::timeout, this, &Bluetooth::listFound);
    m_pairTick.setInterval(250);
    connect(&m_pairTick, &QTimer::timeout, this, &Bluetooth::pairing);
}

QList<QPair<QString, QString>> Bluetooth::devicesIn(const QString &output)
{
    static const QRegularExpression device(
            QStringLiteral("Device (([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}) ?(.*)$"));
    QList<QPair<QString, QString>> devices;
    const QStringList lines = plain(output).split(u'\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QRegularExpressionMatch match = device.match(line.trimmed());
        if (!match.hasMatch())
            continue;
        const QString address = match.captured(1).toUpper();
        const bool seen = std::any_of(devices.cbegin(), devices.cend(),
                                      [&](const auto &other) { return other.first == address; });
        if (!seen)
            devices.append({address, match.captured(3).trimmed()});
    }
    return devices;
}

QString Bluetooth::kindIn(const QString &info)
{
    static const QRegularExpression icon(QStringLiteral("^\\s*Icon:\\s*(\\S+)"),
                                         QRegularExpression::MultilineOption);
    const QString name = icon.match(plain(info)).captured(1);
    if (name == u"input-gaming")
        return QStringLiteral("gamepad");
    if (name == u"input-keyboard")
        return QStringLiteral("keyboard");
    if (name == u"input-mouse" || name == u"input-tablet")
        return QStringLiteral("mouse");
    if (name.startsWith(u"audio-"))
        return QStringLiteral("headphones");
    if (name == u"phone")
        return QStringLiteral("phone");
    if (name == u"computer")
        return QStringLiteral("computer");
    return QStringLiteral("other");
}

void Bluetooth::run(const QStringList &arguments, const Done &done)
{
    const QString own = qEnvironmentVariable("ALBATROSS_BLUETOOTHCTL");
    auto *process = new QProcess(this);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    // In English whatever the computer speaks, so that it can be read.
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));
    process->setProcessEnvironment(environment);
    process->setProcessChannelMode(QProcess::MergedChannels);
    connect(process, &QProcess::finished, this,
            [process, done](int code, QProcess::ExitStatus status) {
                process->deleteLater();
                done(status == QProcess::NormalExit && code == 0,
                     plain(QString::fromUtf8(process->readAll())));
            });
    connect(process, &QProcess::errorOccurred, this, [process, done](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        done(false, {});
    });
    process->start(own.isEmpty() ? QStringLiteral("bluetoothctl") : own, arguments);
    process->closeWriteChannel();
}

void Bluetooth::setWatching(bool watching)
{
    if (watching == m_watch.isActive())
        return;
    if (watching) {
        m_watch.start();
        refresh();
    } else {
        m_watch.stop();
        stopSearch();
    }
    emit watchingChanged();
}

void Bluetooth::learnKinds(const QStringList &addresses, const std::function<void()> &done)
{
    for (const QString &address : addresses) {
        if (m_kinds.contains(address))
            continue;
        run({QStringLiteral("info"), address}, [this, address, addresses, done](bool, const QString &info) {
            m_kinds.insert(address, kindIn(info));
            learnKinds(addresses, done);
        });
        return;
    }
    done();
}

void Bluetooth::refresh()
{
    // Asked again while asking: once more afterwards, as what is being read may
    // be from before a change.
    if (m_refreshing) {
        m_again = true;
        return;
    }
    m_refreshing = true;
    run({QStringLiteral("show")}, [this](bool ok, const QString &shown) {
        const bool before = m_present;
        const bool wasOn = m_powered;
        m_present = ok && shown.contains(QLatin1String("Controller "));
        static const QRegularExpression on(QStringLiteral("Powered:\\s*yes"));
        m_powered = m_present && on.match(shown).hasMatch();
        if (!m_present) {
            m_paired.clear();
            emit changed();
            refreshed();
            return;
        }
        if (before != m_present || wasOn != m_powered)
            emit changed();
        run({QStringLiteral("devices"), QStringLiteral("Paired")}, [this](bool, const QString &listed) {
            const auto paired = devicesIn(listed);
            run({QStringLiteral("devices"), QStringLiteral("Connected")},
                [this, paired](bool, const QString &connectedList) {
                    QSet<QString> connected;
                    for (const auto &device : devicesIn(connectedList))
                        connected.insert(device.first);
                    QStringList addresses;
                    for (const auto &device : paired)
                        addresses.append(device.first);
                    learnKinds(addresses, [this, paired, connected] {
                        QList<QVariantMap> rows;
                        for (const auto &device : paired) {
                            rows.append({{QStringLiteral("address"), device.first},
                                         {QStringLiteral("name"), nameless(device.second)
                                                  ? QStringLiteral("Unnamed device") : device.second},
                                         {QStringLiteral("kind"), m_kinds.value(device.first)},
                                         {QStringLiteral("connected"), connected.contains(device.first)}});
                        }
                        std::stable_sort(rows.begin(), rows.end(), [](const QVariantMap &a, const QVariantMap &b) {
                            if (a["connected"].toBool() != b["connected"].toBool())
                                return a["connected"].toBool();
                            return a["name"].toString().compare(b["name"].toString(), Qt::CaseInsensitive) < 0;
                        });
                        QVariantList list;
                        for (const QVariantMap &row : std::as_const(rows))
                            list.append(row);
                        // Not told again when nothing has changed, so that the
                        // highlight on the page stays where it is.
                        const bool same = list == m_paired;
                        m_paired = list;
                        if (!same)
                            emit changed();
                        refreshed();
                    });
                });
        });
    });
}

void Bluetooth::setPowered(bool on)
{
    if (!m_present)
        return;
    if (!on)
        stopSearch();
    m_problem.clear();
    emit changed();
    run({QStringLiteral("power"), on ? QStringLiteral("on") : QStringLiteral("off")},
        [this, on](bool ok, const QString &output) {
            if (output.contains(QLatin1String("Blocked")))
                m_problem = QStringLiteral("Bluetooth is turned off by a switch or a key on the computer.");
            else if (failed(ok, output) && !output.contains(QLatin1String("succeeded")))
                m_problem = on ? QStringLiteral("Bluetooth could not be turned on.")
                               : QStringLiteral("Bluetooth could not be turned off.");
            emit changed();
            refresh();
        });
}

void Bluetooth::search()
{
    if (m_scan || !m_powered)
        return;
    m_found.clear();
    m_problem.clear();
    const QString own = qEnvironmentVariable("ALBATROSS_BLUETOOTHCTL");
    m_scan = new QProcess(this);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));
    m_scan->setProcessEnvironment(environment);
    m_scan->setStandardOutputFile(QProcess::nullDevice());
    m_scan->setStandardErrorFile(QProcess::nullDevice());
    // BlueZ looks for as long as the program that asked is running.
    const auto ended = [this] {
        if (!m_scan)
            return;
        m_scan->deleteLater();
        m_scan = nullptr;
        m_look.stop();
        emit changed();
        listFound();
    };
    connect(m_scan, &QProcess::finished, this, ended);
    connect(m_scan, &QProcess::errorOccurred, this, [ended](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            ended();
    });
    m_scan->start(own.isEmpty() ? QStringLiteral("bluetoothctl") : own,
                  {QStringLiteral("--timeout"), QStringLiteral("30"), QStringLiteral("scan"), QStringLiteral("on")});
    m_look.start();
    emit changed();
}

void Bluetooth::stopSearch()
{
    if (m_scan)
        m_scan->terminate();
}

void Bluetooth::listFound()
{
    run({QStringLiteral("devices")}, [this](bool, const QString &listed) {
        QSet<QString> paired;
        for (const QVariant &value : std::as_const(m_paired))
            paired.insert(value.toMap()["address"].toString());
        QList<QPair<QString, QString>> fresh;
        QStringList addresses;
        for (const auto &device : devicesIn(listed)) {
            if (paired.contains(device.first) || nameless(device.second))
                continue;
            fresh.append(device);
            addresses.append(device.first);
        }
        learnKinds(addresses, [this, fresh] {
            // Those found first stay first, so that nothing moves under a finger.
            QVariantList list;
            QSet<QString> listed;
            for (const QVariant &value : std::as_const(m_found)) {
                const QString address = value.toMap()["address"].toString();
                const bool still = std::any_of(fresh.cbegin(), fresh.cend(),
                                               [&](const auto &device) { return device.first == address; });
                if (still) {
                    list.append(value);
                    listed.insert(address);
                }
            }
            for (const auto &device : fresh) {
                if (listed.contains(device.first))
                    continue;
                list.append(QVariantMap{{QStringLiteral("address"), device.first},
                                        {QStringLiteral("name"), device.second},
                                        {QStringLiteral("kind"), m_kinds.value(device.first)}});
            }
            if (list != m_found) {
                m_found = list;
                emit changed();
            }
        });
    });
}

QString Bluetooth::nameOf(const QString &address) const
{
    for (const QVariantList *list : {&m_paired, &m_found}) {
        for (const QVariant &value : *list) {
            const QVariantMap device = value.toMap();
            if (device["address"].toString() == address)
                return device["name"].toString();
        }
    }
    return QStringLiteral("the device");
}

void Bluetooth::finish(const QString &problem)
{
    m_working.clear();
    m_problem = problem;
    emit changed();
    refresh();
}

void Bluetooth::refreshed()
{
    m_refreshing = false;
    if (m_again) {
        m_again = false;
        refresh();
    }
}

void Bluetooth::pair(const QString &address)
{
    if (!m_working.isEmpty() || address.isEmpty())
        return;
    stopSearch();
    m_working = address;
    m_problem.clear();
    emit changed();
    // Not with a command on its line: bluetoothctl then has no agent, and BlueZ
    // refuses a device that wants its pairing confirmed ("No agent available"),
    // as the Xbox controller does. Spoken to on its input it has one, as when a
    // person types. It also looks for devices meanwhile, which a device that has
    // only just been found may need to be paired.
    const QString own = qEnvironmentVariable("ALBATROSS_BLUETOOTHCTL");
    m_pair = new QProcess(this);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("LC_ALL"), QStringLiteral("C.UTF-8"));
    m_pair->setProcessEnvironment(environment);
    m_pair->setProcessChannelMode(QProcess::MergedChannels);
    m_pairOutput.clear();
    m_pairFrom = 0;
    m_pairStep = 0;
    m_pairAnswered = 0;
    m_pinsGiven = 0;
    m_compared = false;
    m_code.clear();
    m_pairSince.start();
    // Only while it is the pairing: one given up may still be leaving.
    QProcess *process = m_pair;
    connect(process, &QProcess::readyRead, this, [this, process] {
        if (m_pair != process)
            return;
        m_pairOutput += plain(QString::fromUtf8(process->readAll()));
        pairing();
    });
    connect(process, &QProcess::finished, this, [this, process] {
        if (m_pair == process)
            endPairing(QStringLiteral("Could not pair with %1. Put it in pairing mode and try again.")
                               .arg(nameOf(m_working)));
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (m_pair == process && error == QProcess::FailedToStart)
            endPairing(QStringLiteral("Could not pair with %1.").arg(nameOf(m_working)));
    });
    m_pairTick.start();
    // Able to show numbers and to take yes or no, not to have numbers typed in: a
    // device with a screen then shows the same numbers as the computer, and a
    // keyboard is given numbers to type on it.
    process->start(own.isEmpty() ? QStringLiteral("bluetoothctl") : own,
                   {QStringLiteral("--agent"), QStringLiteral("DisplayYesNo")});
}

void Bluetooth::pairing()
{
    if (!m_pair)
        return;
    const QString address = m_working;
    const QString name = nameOf(address);
    const QString since = m_pairOutput.mid(m_pairFrom);
    const qint64 elapsed = m_pairSince.elapsed();
    const auto say = [this](const QString &line, int step) {
        m_pair->write((line + u'\n').toUtf8());
        m_pairStep = step;
        m_pairFrom = m_pairOutput.size();
        m_pairSince.restart();
    };
    enum { Starting, Looking, Pairing, Trusting, Connecting };
    switch (m_pairStep) {
    case Starting:
        if (since.contains(QLatin1String("Agent registered")) || elapsed > 3000)
            say(QStringLiteral("scan on"), Looking);
        return;
    case Looking:
        // Paired once it has been seen again, or tried anyway after a while.
        if ((m_pairOutput.contains(QLatin1String("Device ") + address) && elapsed > 2000) || elapsed > 10000)
            say(QStringLiteral("pair ") + address, Pairing);
        return;
    case Pairing: {
        // Numbers for the person to compare: the device shows them too. Only the
        // person answers (answer()), so that nobody nearby can come in between.
        static const QRegularExpression compare(QStringLiteral("Confirm passkey (\\d{6}) \\(yes/no\\)"));
        // Numbers to type on the device, a keyboard, then Enter. BlueZ writes them
        // again as each is typed; they stay the same.
        static const QRegularExpression shown(QStringLiteral("\\[agent\\] (?:Passkey|PIN code): (\\w+)"));
        if (!m_compared) {
            const QRegularExpressionMatch match = compare.match(since);
            if (match.hasMatch() && m_code.isEmpty()) {
                m_code = {{QStringLiteral("kind"), QStringLiteral("compare")},
                          {QStringLiteral("digits"), match.captured(1)},
                          {QStringLiteral("name"), name}};
                emit changed();
            }
        }
        QRegularExpressionMatchIterator typed = shown.globalMatch(since);
        QString digits;
        while (typed.hasNext())
            digits = typed.next().captured(1);
        if (!digits.isEmpty() && m_code.value(QStringLiteral("digits")).toString() != digits) {
            m_code = {{QStringLiteral("kind"), QStringLiteral("type")},
                      {QStringLiteral("digits"), digits},
                      {QStringLiteral("name"), name}};
            emit changed();
        }
        // An old device that asks for a PIN code. A keyboard is given one to type on
        // it; anything else is tried once with 0000, which most old headsets have.
        if (int(since.count(QLatin1String("Enter PIN code:"))) > m_pinsGiven) {
            if (m_pinsGiven > 0) {
                endPairing(QStringLiteral("Could not pair with %1. It asks for a PIN other than 0000.").arg(name));
                return;
            }
            ++m_pinsGiven;
            QString pin = QStringLiteral("0000");
            if (m_kinds.value(address) == QLatin1String("keyboard")) {
                pin = QStringLiteral("%1").arg(QRandomGenerator::system()->bounded(1000000), 6, 10, QChar(u'0'));
                m_code = {{QStringLiteral("kind"), QStringLiteral("type")},
                          {QStringLiteral("digits"), pin},
                          {QStringLiteral("name"), name}};
                emit changed();
            }
            m_pair->write((pin + u'\n').toUtf8());
        }
        // Numbers to type on the computer are not asked for (DisplayYesNo above),
        // but a device could still ask.
        if (since.contains(QLatin1String("Enter passkey"))) {
            endPairing(QStringLiteral("Could not pair with %1. It asks for numbers to be typed on the "
                                      "computer, which Albatross cannot do yet.").arg(name));
            return;
        }
        // "Accept pairing" and "Authorize service": the person asked for this
        // device by choosing it. Never the numbers to compare.
        const int asked = int(since.count(QLatin1String("Accept pairing (yes/no)"))
                              + since.count(QRegularExpression(QStringLiteral("Authorize service \\S+ \\(yes/no\\)"))));
        for (; m_pairAnswered < asked; ++m_pairAnswered)
            m_pair->write("yes\n");
        if (since.contains(QLatin1String("Pairing successful")) || since.contains(QLatin1String("AlreadyExists"))) {
            if (!m_code.isEmpty()) {
                m_code.clear();
                emit changed();
            }
            say(QStringLiteral("trust ") + address, Trusting);
        } else if (since.contains(QLatin1String("Failed to pair")) || since.contains(QLatin1String("not available"))
                   || elapsed > (m_code.isEmpty() && !m_compared ? 40000 : 90000)) {
            endPairing(QStringLiteral("Could not pair with %1. Put it in pairing mode and try again.").arg(name));
        }
        return;
    }
    case Trusting:
        // Trusted, it may connect by itself when it is turned on.
        if (since.contains(QLatin1String("trust succeeded")) || since.contains(QLatin1String("Failed"))
            || elapsed > 5000)
            say(QStringLiteral("connect ") + address, Connecting);
        return;
    case Connecting:
        if (since.contains(QLatin1String("Connection successful")) || since.contains(QLatin1String("Failed"))
            || elapsed > 20000) {
            for (qsizetype i = 0; i < m_found.size(); ++i) {
                if (m_found[i].toMap()["address"].toString() == address)
                    m_found.removeAt(i--);
            }
            endPairing({});
            emit pairedWith(name);
        }
        return;
    }
}

void Bluetooth::answer(bool same)
{
    if (!m_pair || m_code.value(QStringLiteral("kind")).toString() != QLatin1String("compare"))
        return;
    const QString name = m_code.value(QStringLiteral("name")).toString();
    m_compared = true;
    m_code.clear();
    if (!same) {
        m_pair->write("no\n");
        endPairing(QStringLiteral("Not paired with %1: the numbers were not the same.").arg(name));
        return;
    }
    m_pair->write("yes\n");
    emit changed();
}

void Bluetooth::cancelPairing()
{
    if (m_pair)
        endPairing({});
}

void Bluetooth::endPairing(const QString &problem)
{
    m_pairTick.stop();
    m_code.clear();
    if (QProcess *process = std::exchange(m_pair, nullptr)) {
        if (process->state() == QProcess::NotRunning) {
            process->deleteLater();
        } else {
            // Stops looking and leaves; a pairing not finished is given up with it.
            process->write("scan off\nquit\n");
            process->closeWriteChannel();
            connect(process, &QProcess::finished, process, &QObject::deleteLater);
            QTimer::singleShot(3000, process, [process] { process->kill(); });
        }
    }
    finish(problem);
}

void Bluetooth::connectTo(const QString &address)
{
    if (!m_working.isEmpty())
        return;
    const QString name = nameOf(address);
    m_working = address;
    m_problem.clear();
    emit changed();
    run({QStringLiteral("--timeout"), QStringLiteral("20"), QStringLiteral("connect"), address},
        [this, name](bool ok, const QString &output) {
            const bool connected = output.contains(QLatin1String("successful")) || !failed(ok, output);
            finish(connected ? QString()
                             : QStringLiteral("Could not connect to %1. Turn it on and try again.").arg(name));
        });
}

void Bluetooth::disconnectFrom(const QString &address)
{
    if (!m_working.isEmpty())
        return;
    const QString name = nameOf(address);
    m_working = address;
    m_problem.clear();
    emit changed();
    run({QStringLiteral("disconnect"), address}, [this, name](bool ok, const QString &output) {
        finish(failed(ok, output) && !output.contains(QLatin1String("successful"))
               ? QStringLiteral("Could not disconnect %1.").arg(name) : QString());
    });
}

void Bluetooth::remove(const QString &address)
{
    if (!m_working.isEmpty())
        return;
    const QString name = nameOf(address);
    m_working = address;
    m_problem.clear();
    emit changed();
    run({QStringLiteral("remove"), address}, [this, address, name](bool ok, const QString &output) {
        m_kinds.remove(address);
        finish(failed(ok, output) && !output.contains(QLatin1String("removed"))
               ? QStringLiteral("Could not remove %1.").arg(name) : QString());
    });
}
