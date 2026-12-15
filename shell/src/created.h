#pragma once

#include <QDateTime>
#include <QString>

// When a file was made. Linux remembers that itself, but Inks and Cells save by
// putting a new file in the old one's place, which would make it new every time.
// So the date is kept with the file, in an attribute that follows it when it is
// renamed or moved.
namespace Created {

// Invalid if there is no such file, or the disk does not tell.
QDateTime of(const QString &path);
void keep(const QString &path, const QDateTime &when);

}
