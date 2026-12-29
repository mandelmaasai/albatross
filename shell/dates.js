.pragma library

// How dates are written, as chosen under Settings, Regional settings (Prefs.dateFormat).
var formats = [
    { key: "iso", example: "2026-12-29" },
    { key: "long", example: "29 December 2026" },
    { key: "short", example: "29/12/2026" }
]

// A date as it is chosen to be written.
function format(date, kind) {
    if (!date || isNaN(date))
        return ""
    if (kind === "long")
        return date.toLocaleDateString(Qt.locale("en_GB"), "d MMMM yyyy")
    if (kind === "short")
        return Qt.formatDate(date, "dd/MM/yyyy")
    return Qt.formatDate(date, "yyyy-MM-dd")
}

// Without the year, for dates this year, where a format has one to leave out.
function short(date, kind) {
    if (!date || isNaN(date))
        return ""
    if (kind === "long")
        return date.toLocaleDateString(Qt.locale("en_GB"), "d MMMM")
    if (kind === "short")
        return Qt.formatDate(date, "dd/MM")
    return Qt.formatDate(date, "MM-dd")
}
