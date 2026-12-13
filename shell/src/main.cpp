#include "profiles.h"

#include <QFile>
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
        program = QFile::encodeName(app.applicationFilePath());

        QQmlApplicationEngine engine;
        QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                         [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
        // Whoever has logged in gets Albatross; otherwise one logs in first.
        engine.loadFromModule("Albatross", Profiles().currentId().isEmpty() ? "Login" : "Main");
        code = app.exec();
    }
    // Started again from the beginning, so that nothing of one profile is left
    // for the next.
    if (code == Profiles::restart) {
        execv(program.constData(), argv);
        return 1;
    }
    return code;
}
