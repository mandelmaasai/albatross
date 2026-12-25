#pragma once

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>
#include <atomic>

class QThread;

// How the disk is used, for the pie chart in Settings: what there is in all, what
// is left, and what Diggy (the document folder) and the apps take. What is used
// but is neither is Albatross: the system and its settings.
class Storage : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // In bytes.
    Q_PROPERTY(qint64 total READ total NOTIFY changed)
    Q_PROPERTY(qint64 free READ free NOTIFY changed)
    Q_PROPERTY(qint64 albatross READ albatross NOTIFY changed)
    Q_PROPERTY(qint64 diggy READ diggy NOTIFY changed)
    Q_PROPERTY(qint64 apps READ apps NOTIFY changed)
    // True while the folders are being measured.
    Q_PROPERTY(bool measuring READ measuring NOTIFY measuringChanged)
    // The disk Albatross runs from is encrypted as a whole, with LUKS.
    Q_PROPERTY(bool encrypted READ encrypted CONSTANT)

public:
    explicit Storage(QObject *parent = nullptr);
    ~Storage() override;

    qint64 total() const { return m_total; }
    qint64 free() const { return m_free; }
    qint64 albatross() const { return m_albatross; }
    qint64 diggy() const { return m_diggy; }
    qint64 apps() const { return m_apps; }
    bool measuring() const { return m_measuring; }
    bool encrypted() const { return m_encrypted; }

    // Measures again, in the background. Folders are counted once even when files
    // are linked, as Flatpak does.
    Q_INVOKABLE void refresh();

    // What a folder takes on the disk, with files that are linked counted once.
    static qint64 sizeOf(const QStringList &folders, const std::atomic_bool &stop);

signals:
    void changed();
    void measuringChanged();

private:
    qint64 m_total = 0;
    qint64 m_free = 0;
    qint64 m_albatross = 0;
    qint64 m_diggy = 0;
    qint64 m_apps = 0;
    bool m_measuring = false;
    bool m_encrypted = false;
    QThread *m_thread = nullptr;
    std::atomic_bool m_stop = false;
};
