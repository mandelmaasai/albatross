#include "courier.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QJsonDocument>
#include <QPainter>
#include <QUuid>

namespace {
// Pictures for linking and long histories fit well within this.
constexpr qint64 longestLine = 8 * 1024 * 1024;

// Beside Albatross. ALBATROSS_COURIER names another, for the tests.
QString helper()
{
    const QString named = qEnvironmentVariable("ALBATROSS_COURIER");
    return named.isEmpty()
            ? QCoreApplication::applicationDirPath() + QLatin1String("/albatross-courier")
            : named;
}
}

Courier::Courier(QObject *parent)
    : QObject(parent)
    , m_program(helper())
    , m_available(QFileInfo(m_program).isExecutable())
{
    // What it has to complain about is shown with the rest of Albatross's.
    m_process.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    // It runs all the time while WhatsApp's notices are on, so Go is asked to
    // collect its garbage before it grows past this. A soft limit: a long
    // history or a big picture may still take more for a moment.
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    if (!environment.contains(QStringLiteral("GOMEMLIMIT")))
        environment.insert(QStringLiteral("GOMEMLIMIT"), QStringLiteral("64MiB"));
    m_process.setProcessEnvironment(environment);
    connect(&m_process, &QProcess::readyReadStandardOutput, this, &Courier::readLines);
    connect(&m_process, &QProcess::finished, this, &Courier::stopped);
}

Courier::~Courier()
{
    if (m_process.state() == QProcess::NotRunning)
        return;
    m_process.disconnect(this);
    // It ends when there is no more to read.
    m_process.closeWriteChannel();
    if (!m_process.waitForFinished(2000))
        m_process.kill();
}

void Courier::send(const QVariantMap &command)
{
    emit sending(command);
    if (!m_available || m_pretending)
        return;
    if (m_process.state() == QProcess::NotRunning) {
        const QString store = QDir::homePath() + QLatin1String("/.local/share/albatross");
        QDir().mkpath(store);
        QFile::setPermissions(store, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        m_process.start(m_program, {QStringLiteral("--store"), store});
    }
    m_process.write(QJsonDocument(QJsonObject::fromVariantMap(command))
                            .toJson(QJsonDocument::Compact) + '\n');
}

QVariantMap Courier::preparePicture(const QString &path) const
{
    constexpr int largestSide = 1600;
    constexpr int thumbSide = 72;

    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage image = reader.read();
    if (image.isNull())
        return {};
    if (qMax(image.width(), image.height()) > largestSide)
        image = image.scaled(largestSide, largestSide, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    // A new picture on white, as JPEG has no transparency. Nothing but what is
    // to be seen comes with it.
    QImage flat(image.size(), QImage::Format_RGB32);
    flat.fill(Qt::white);
    QPainter(&flat).drawImage(0, 0, image);

    const QString folder = QDir::homePath() + QLatin1String("/.local/share/albatross/outgoing");
    QDir().mkpath(folder);
    QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    const QString ready = folder + u'/' + QUuid::createUuid().toString(QUuid::WithoutBraces)
            + QLatin1String(".jpg");
    if (!flat.save(ready, "JPEG", 85))
        return {};

    QByteArray thumb;
    QBuffer buffer(&thumb);
    buffer.open(QIODevice::WriteOnly);
    flat.scaled(thumbSide, thumbSide, Qt::KeepAspectRatio, Qt::SmoothTransformation)
            .save(&buffer, "JPEG", 60);
    return {{QStringLiteral("path"), ready},
            {QStringLiteral("thumb"), QString::fromLatin1(thumb.toBase64())},
            {QStringLiteral("width"), flat.width()},
            {QStringLiteral("height"), flat.height()}};
}

void Courier::pretend(bool available)
{
    m_pretending = true;
    if (m_available == available)
        return;
    m_available = available;
    emit availableChanged();
}

void Courier::deliver(const QByteArray &line)
{
    const QJsonDocument event = QJsonDocument::fromJson(line);
    if (event.isObject())
        emit received(event.object().toVariantMap());
}

void Courier::readLines()
{
    while (m_process.canReadLine())
        deliver(m_process.readLine());
    if (m_process.bytesAvailable() > longestLine)
        m_process.kill();
}
