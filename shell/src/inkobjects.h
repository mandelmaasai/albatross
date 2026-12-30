#pragma once

#include <QTextFormat>

// A table or a picture in Inks has a paragraph of its own in the text: one
// character of this type, as high as what is shown over it. So text is above it
// or below it, never beside it, and it moves with the text around it.
namespace InkObjects {

constexpr int type = QTextFormat::UserObject + 1;
// Which table or picture, as the "anchor" of the one in the document's list.
constexpr int idProperty = QTextFormat::UserProperty + 20;
constexpr int kindProperty = QTextFormat::UserProperty + 21;
enum Kind { Table = 1, Picture = 2 };

} // namespace InkObjects
