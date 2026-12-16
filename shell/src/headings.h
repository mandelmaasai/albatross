#pragma once

#include <QtGlobal>

// The headings of a document: Title 1 to Title 4. Normal text is level 0.
namespace Headings {

constexpr int highest = 4;

// The size in points of text at a level, when normal text has this size.
inline double size(int level, double normal)
{
    static const double factors[] = {1, 1.85, 1.5, 1.25, 1.1};
    return qRound(normal * factors[qBound(0, level, highest)] * 2) / 2.0;
}

}
