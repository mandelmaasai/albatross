#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Looks for files and folders in Diggy by their names, for the search box on the
// home screen. Only names are read, never what is in a file, and nothing is kept.
class Finder : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    // At most "most" of those whose name holds the text, the best first, as
    // {path, name, folder, isFolder, rank}. The folder is as shown to the user.
    // The rank is 0 when the name starts with the text, 1 when a word in it
    // does, and 2 otherwise. Nothing hidden is found, such as the trash, and no
    // links are followed.
    Q_INVOKABLE QVariantList find(const QString &text, int most) const;
};
