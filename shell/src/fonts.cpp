#include "fonts.h"

#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>

void useInterfaceFont()
{
    for (const char *weight : {"Regular", "Medium", "Bold"}) {
        const QString file = QStringLiteral(":/qt/qml/Albatross/fonts/Poppins-%1.ttf")
                                     .arg(QLatin1String(weight));
        if (QFontDatabase::addApplicationFont(file) < 0)
            qWarning("Could not load %s", qPrintable(file));
    }
    QFont font = QGuiApplication::font();
    font.setFamilies({QStringLiteral("Poppins")});
    QGuiApplication::setFont(font);
}
