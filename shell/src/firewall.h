#pragma once

#include <QObject>
#include <QStringList>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

// The firewall, for Security Control in Settings: whether it is on, and the
// rules an owner has added to it. Read from /etc/albatross/firewall, which
// everybody may read; changed by /usr/libexec/albatross/firewall
// (distro/package/firewall) through sudo, which lets only an owner through, with
// their password, except for turning it on.
// ALBATROSS_FIREWALL names a program to use in its place, for the tests.
class Firewall : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Only the installed Albatross has it.
    Q_PROPERTY(bool available READ available NOTIFY changed)
    // "on", "off", or "" where it cannot be known.
    Q_PROPERTY(QString state READ state NOTIFY changed)
    // Each as {direction: "in" or "out", protocol: "tcp", "udp" or "both", port:
    // "22" or "1714-1764", from: "local" or "any", name}. Rules only let through.
    // Allow all outgoing traffic is one with protocol and port "all".
    Q_PROPERTY(QVariantList rules READ rules NOTIFY changed)
    // Allow all outgoing traffic is among the rules, so nothing going out is stopped.
    Q_PROPERTY(bool everythingOut READ everythingOut NOTIFY changed)
    // The names of the rules that stopped a port going out, from before rules only
    // let through: they are left out, and said once, until the rules are changed.
    Q_PROPERTY(QStringList dropped READ dropped NOTIFY changed)
    // A change is under way.
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    // The networks an owner trusts, each as {uuid, name}: what comes from one of them
    // is let in while the computer is on it.
    Q_PROPERTY(QVariantList trusted READ trusted NOTIFY changed)

public:
    explicit Firewall(QObject *parent = nullptr);

    bool available() const;
    QString state() const { return m_state; }
    QVariantList rules() const { return m_rules; }
    bool everythingOut() const;
    QStringList dropped() const { return m_dropped; }
    bool busy() const { return m_busy; }
    QVariantList trusted() const { return m_trusted; }

    // Reads the state and the rules again: each time the page is shown.
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void add(const QString &direction, const QString &protocol, const QString &port,
                         const QString &from, const QString &name, const QString &password);
    // Puts another rule in the place of the one at index.
    Q_INVOKABLE void change(int index, const QString &direction, const QString &protocol,
                            const QString &port, const QString &from, const QString &name,
                            const QString &password);
    Q_INVOKABLE void remove(int index, const QString &password);
    // Removes Allow all outgoing traffic, at index, and with web lets out the web in its
    // place (TCP 80, TCP and UDP 443), unless it is already.
    Q_INVOKABLE void removeEverything(int index, bool web, const QString &password);
    // Puts Allow all outgoing traffic back, first.
    Q_INVOKABLE void letEverythingOut(const QString &password);
    // Off needs the password; on does not.
    Q_INVOKABLE void turn(bool on, const QString &password = {});

    // Trusting a saved network needs the password; not trusting it does not.
    Q_INVOKABLE void trust(const QString &uuid, const QString &name, const QString &password);
    Q_INVOKABLE void distrust(const QString &uuid);
    Q_INVOKABLE bool isTrusted(const QString &uuid) const;

    // Whether a port, as "22" or "1714-1764", can be used in a rule.
    Q_INVOKABLE static bool goodPort(const QString &port);

signals:
    void changed();
    // A change was made.
    void done();
    // A change was not made; the reason, to show, such as "Wrong password."
    void failed(const QString &problem);

private:
    static QString rulesFile();
    static QString trustedFile();
    void run(const QString &command, const QByteArray &input = {});
    void save(const QVariantList &rules, const QString &password);

    QString m_state;
    QVariantList m_rules;
    QStringList m_dropped;
    QVariantList m_trusted;
    bool m_busy = false;
};
