import QtQuick

// What makes Albatross easier to see and calmer, in Settings, Accessibility, and behind
// the button on the login screen: each with a switch, and a few words about it. They are
// kept in Prefs and used at once, most of them by Theme.
Column {
    id: choices

    readonly property var list: [
        { key: "highContrast", name: "High contrast", about: "Darker text and clearer lines." },
        { key: "reduceTransparency", name: "Reduce transparency",
          about: "Solid surfaces, with nothing showing through." },
        { key: "reduceMotion", name: "Reduce motion",
          about: "Windows and notices appear at once, and moving pictures stand still." }
    ]

    // Puts the keys on the first.
    function begin() {
        rows.itemAt(0).children[0].forceActiveFocus()
    }

    spacing: 16

    Repeater {
        id: rows

        model: choices.list

        delegate: Column {
            id: entry

            required property var modelData

            width: choices.width
            spacing: 6

            Toggle {
                objectName: "toggle-" + entry.modelData.key
                width: parent.width
                text: entry.modelData.name
                // High contrast already takes away what is seen through.
                enabled: entry.modelData.key !== "reduceTransparency" || !Prefs.highContrast
                opacity: enabled ? 1 : 0.6
                checked: Prefs[entry.modelData.key] === true || !enabled
                onToggled: Prefs[entry.modelData.key] = !Prefs[entry.modelData.key]
            }
            Text {
                x: 18
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                text: entry.modelData.key === "reduceTransparency" && Prefs.highContrast
                      ? "Always on with High contrast." : entry.modelData.about
                color: Theme.muted
                font.pixelSize: 15
            }
        }
    }
}
