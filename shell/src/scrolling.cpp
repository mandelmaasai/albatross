#include "scrolling.h"

#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>

bool Scrolling::available() const
{
    return !qEnvironmentVariableIsEmpty("ALBATROSS_LABWC");
}

void Scrolling::setReversed(bool reversed)
{
    if (!available())
        return;
    const QString path = qEnvironmentVariable("ALBATROSS_LABWC") + QStringLiteral("/rc.xml");
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QString before = QString::fromUtf8(file.readAll());
    file.close();

    static const QRegularExpression ours(QStringLiteral("  <libinput>.*?</libinput>\n"),
                                         QRegularExpression::DotMatchesEverythingOption);
    // Nothing has been turned round, and nothing is to be.
    if (!reversed && !before.contains(ours))
        return;
    QString after = before;
    after.remove(ours);
    const qsizetype end = after.lastIndexOf(QStringLiteral("</labwc_config>"));
    if (end < 0)
        return;
    // Also "no" is written out: otherwise labwc leaves a mouse as it was.
    after.insert(end, QStringLiteral("  <libinput>\n"
                                     "    <device category=\"default\">\n"
                                     "      <naturalScroll>%1</naturalScroll>\n"
                                     "    </device>\n"
                                     "  </libinput>\n")
                              .arg(reversed ? QStringLiteral("yes") : QStringLiteral("no")));
    if (after == before)
        return;
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly))
        return;
    out.write(after.toUtf8());
    if (out.commit() && !qEnvironmentVariableIsEmpty("LABWC_PID"))
        QProcess::startDetached(QStringLiteral("labwc"), {QStringLiteral("--reconfigure")});
}
