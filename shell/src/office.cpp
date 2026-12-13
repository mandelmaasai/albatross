#include "office.h"

#include <QDir>

namespace {

const auto relationsSpace = QStringLiteral("http://schemas.openxmlformats.org/package/2006/relationships");
const auto typesSpace = QStringLiteral("http://schemas.openxmlformats.org/package/2006/content-types");

// "word/document.xml" is described by "word/_rels/document.xml.rels".
QString relationsName(const QString &part)
{
    if (part.isEmpty())
        return QStringLiteral("_rels/.rels");
    const qsizetype slash = part.lastIndexOf(QLatin1Char('/'));
    return part.left(slash + 1) + QStringLiteral("_rels/") + part.mid(slash + 1)
            + QStringLiteral(".rels");
}

} // namespace

QByteArray Office::xml(const std::function<void(QXmlStreamWriter &)> &write)
{
    QByteArray result;
    QXmlStreamWriter writer(&result);
    writer.writeStartDocument(QStringLiteral("1.0"), true);
    write(writer);
    writer.writeEndDocument();
    return result;
}

QString Office::clean(const QString &text)
{
    QString result;
    result.reserve(text.size());
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (c.isHighSurrogate()) {
            if (i + 1 < text.size() && text.at(i + 1).isLowSurrogate()) {
                result += c;
                result += text.at(++i);
            }
        } else if ((c >= u' ' || c == u'\t' || c == u'\n') && !c.isSurrogate()
                   && c.unicode() < 0xfffe) {
            result += c;
        }
    }
    return result;
}

QString Office::attribute(const QXmlStreamReader &reader, const char *name)
{
    const auto attributes = reader.attributes();
    for (const QXmlStreamAttribute &attribute : attributes) {
        if (attribute.name() == QLatin1String(name))
            return attribute.value().toString();
    }
    return QString();
}

QHash<QString, Office::Relation> Office::relations(const Zip::Reader &zip, const QString &part)
{
    QHash<QString, Relation> result;
    const QString folder = part.left(part.lastIndexOf(QLatin1Char('/')) + 1);
    QXmlStreamReader reader(zip.read(relationsName(part)));
    while (!reader.atEnd()) {
        if (reader.readNext() != QXmlStreamReader::StartElement
                || reader.name() != QLatin1String("Relationship"))
            continue;
        Relation relation;
        relation.type = attribute(reader, "Type").section(QLatin1Char('/'), -1);
        relation.target = attribute(reader, "Target");
        relation.external = attribute(reader, "TargetMode") == QLatin1String("External");
        if (!relation.external) {
            relation.target = relation.target.startsWith(QLatin1Char('/'))
                    ? relation.target.mid(1)
                    : QDir::cleanPath(folder + relation.target);
        }
        result.insert(attribute(reader, "Id"), relation);
    }
    return result;
}

QString Office::mainPart(const Zip::Reader &zip, const QString &otherwise)
{
    const auto found = relations(zip, QString());
    for (const Relation &relation : found) {
        if (relation.type == QLatin1String("officeDocument") && !relation.external)
            return relation.target;
    }
    return otherwise;
}

QByteArray Office::package(QList<Zip::File> files, const QString &main,
                           const QList<std::pair<QString, QString>> &overrides,
                           const QList<std::pair<QString, QString>> &defaults)
{
    const QByteArray types = xml([&](QXmlStreamWriter &writer) {
        auto extension = [&writer](const QString &ending, const QString &type) {
            writer.writeEmptyElement(QStringLiteral("Default"));
            writer.writeAttribute(QStringLiteral("Extension"), ending);
            writer.writeAttribute(QStringLiteral("ContentType"), type);
        };
        auto part = [&writer](const QString &name, const QString &type) {
            writer.writeEmptyElement(QStringLiteral("Override"));
            writer.writeAttribute(QStringLiteral("PartName"), name);
            writer.writeAttribute(QStringLiteral("ContentType"), type);
        };
        writer.writeStartElement(QStringLiteral("Types"));
        writer.writeDefaultNamespace(typesSpace);
        extension(QStringLiteral("rels"),
                  QStringLiteral("application/vnd.openxmlformats-package.relationships+xml"));
        extension(QStringLiteral("xml"), QStringLiteral("application/xml"));
        for (const auto &[ending, type] : defaults)
            extension(ending, type);
        for (const auto &[name, type] : overrides)
            part(name, type);
        part(QStringLiteral("/docProps/app.xml"),
             QStringLiteral("application/vnd.openxmlformats-officedocument.extended-properties+xml"));
        writer.writeEndElement();
    });

    const QByteArray start = xml([&](QXmlStreamWriter &writer) {
        const auto base = QStringLiteral("http://schemas.openxmlformats.org/officeDocument/2006/relationships/");
        writer.writeStartElement(QStringLiteral("Relationships"));
        writer.writeDefaultNamespace(relationsSpace);
        const std::pair<QString, QString> targets[] = {
            {QStringLiteral("officeDocument"), main},
            {QStringLiteral("extended-properties"), QStringLiteral("docProps/app.xml")},
        };
        int id = 0;
        for (const auto &[type, target] : targets) {
            writer.writeEmptyElement(QStringLiteral("Relationship"));
            writer.writeAttribute(QStringLiteral("Id"), QStringLiteral("rId%1").arg(++id));
            writer.writeAttribute(QStringLiteral("Type"), base + type);
            writer.writeAttribute(QStringLiteral("Target"), target);
        }
        writer.writeEndElement();
    });

    const QByteArray application = xml([](QXmlStreamWriter &writer) {
        writer.writeStartElement(QStringLiteral("Properties"));
        writer.writeDefaultNamespace(QStringLiteral(
                "http://schemas.openxmlformats.org/officeDocument/2006/extended-properties"));
        writer.writeTextElement(QStringLiteral("Application"), QStringLiteral("Albatross"));
        writer.writeEndElement();
    });

    files.prepend({QStringLiteral("docProps/app.xml"), application});
    files.prepend({QStringLiteral("_rels/.rels"), start});
    files.prepend({QStringLiteral("[Content_Types].xml"), types});
    return Zip::write(files);
}

bool Office::madeByAlbatross(const Zip::Reader &zip)
{
    QXmlStreamReader reader(zip.read(QStringLiteral("docProps/app.xml")));
    while (!reader.atEnd()) {
        if (reader.readNext() == QXmlStreamReader::StartElement
                && reader.name() == QLatin1String("Application"))
            return reader.readElementText() == QLatin1String("Albatross");
    }
    return false;
}
