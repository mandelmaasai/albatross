#include "firefoxlook.h"
#include "fonts.h"
#include "foldermodel.h"
#include "otherwindows.h"
#include "profiles.h"

#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QtQml/qqmlextensionplugin.h>

#include <unistd.h>

Q_IMPORT_QML_PLUGIN(AlbatrossPlugin)

int main(int argc, char *argv[])
{
    QByteArray program;
    int code = 0;
    {
        QGuiApplication app(argc, argv);
        app.setApplicationName(QStringLiteral("Albatross"));
        // Tells its window apart from other programs'.
        app.setDesktopFileName(QString::fromLatin1(OtherWindows::own));
        app.setApplicationVersion(QString::fromLatin1(ALBATROSS_VERSION));
        // Without the profile's link, if started through one.
        const QString real = QFileInfo(app.applicationFilePath()).canonicalFilePath();
        program = QFile::encodeName(real);
#ifdef Q_OS_MACOS
        // Starts again under the profile's own name, see Profiles::programFor.
        QByteArray wanted = QFile::encodeName(Profiles::programFor(real));
        if (QFileInfo(QFile::decodeName(wanted)).fileName()
                != QFileInfo(QFile::decodeName(argv[0])).fileName()) {
            argv[0] = wanted.data();
            execv(wanted.constData(), argv);
            return 1;
        }
#endif

        useInterfaceFont();

        QQmlApplicationEngine engine;
        QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                         [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
        // Whoever has logged in gets Albatross; otherwise one logs in first.
        const bool loggedIn = !Profiles().currentId().isEmpty();
        // Installed, the home folder is the profile's own.
        if (loggedIn && Profiles::system())
            FolderModel::pointAppsHere();
#ifdef Q_OS_LINUX
        // Larger buttons in Firefox, from its next start.
        if (loggedIn)
            FirefoxLook::apply();
#endif
        engine.loadFromModule("Albatross", loggedIn ? "Main" : "Login");
        code = app.exec();
    }
    // Started again from the beginning, so that nothing of one profile is left
    // for the next.
    if (code == Profiles::restart) {
        argv[0] = program.data();
        execv(program.constData(), argv);
        return 1;
    }
    return code;
}
