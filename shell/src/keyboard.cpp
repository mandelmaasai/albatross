#include "keyboard.h"

#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>

QString Keyboards::computer()
{
    // There may be more than one, with commas between: the first is in use.
    const QString first = qEnvironmentVariable("XKB_DEFAULT_LAYOUT").section(u',', 0, 0);
    return first.isEmpty() ? QStringLiteral("us") : first;
}

void Keyboards::setLayout(const QString &code)
{
    static const QRegularExpression plain(QStringLiteral("^[a-z]{2,3}$"));
    const QString folder = qEnvironmentVariable("ALBATROSS_LABWC");
    if (folder.isEmpty() || !plain.match(code).hasMatch())
        return;
    const QString path = folder + QStringLiteral("/environment");
    QString before;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly))
        before = QString::fromUtf8(file.readAll());
    file.close();

    // What else is written there stays.
    QStringList lines = before.split(u'\n', Qt::SkipEmptyParts);
    lines.removeIf([](const QString &line) {
        return line.startsWith(QLatin1String("XKB_DEFAULT_LAYOUT="))
                || line.startsWith(QLatin1String("XKB_DEFAULT_VARIANT="));
    });
    // A variant belongs to the layout it was chosen for.
    lines << QStringLiteral("XKB_DEFAULT_LAYOUT=") + code
          << QStringLiteral("XKB_DEFAULT_VARIANT=");
    const QString after = lines.join(u'\n') + u'\n';
    if (after == before)
        return;
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly))
        return;
    out.write(after.toUtf8());
    if (out.commit() && !qEnvironmentVariableIsEmpty("LABWC_PID"))
        QProcess::startDetached(QStringLiteral("labwc"), {QStringLiteral("--reconfigure")});
}
