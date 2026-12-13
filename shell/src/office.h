#pragma once

#include "zip.h"

#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#include <functional>

// What DOCX and XLSX files have in common. Both are zip files with XML inside.
namespace Office {

struct Relation
{
    QString type;
    // A file in the zip, or an address if external.
    QString target;
    bool external = false;
};

// One XML file, written by the given function.
QByteArray xml(const std::function<void(QXmlStreamWriter &)> &write);

// Without the characters that XML cannot hold.
QString clean(const QString &text);

// The value of an attribute, whatever prefix it has.
QString attribute(const QXmlStreamReader &reader, const char *name);

// What a part of the file points at, by id. An empty part is the package itself.
QHash<QString, Relation> relations(const Zip::Reader &zip, const QString &part);
// The part where the document or the workbook begins.
QString mainPart(const Zip::Reader &zip, const QString &otherwise);

// Adds what both formats need around their own files and zips it all. The
// overrides are the parts and their content types.
QByteArray package(QList<Zip::File> files, const QString &main,
                   const QList<std::pair<QString, QString>> &overrides,
                   const QList<std::pair<QString, QString>> &defaults = {});
// Whether Albatross wrote the file, so that nothing made by another program is
// written over.
bool madeByAlbatross(const Zip::Reader &zip);

} // namespace Office
