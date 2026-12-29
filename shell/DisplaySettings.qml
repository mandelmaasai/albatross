import QtQuick

// Settings, Display: the screens that are connected, and what they show. A screen
// that is connected shows the same as the built-in one at first (Screens).
Column {
    id: display

    readonly property bool lid: Screens.lidClosed
    // The other screen by its own name, as it presents itself ("Samsung C24F390").
    readonly property string other: {
        const found = Screens.list.find(screen => !screen.primary)
        return !found || found.label === "External screen" ? "the external screen" : found.label
    }
    readonly property string otherFirst: other.charAt(0).toUpperCase() + other.slice(1)
    readonly property var help: ({
        mirror: "Both screens show the home screen. " + otherFirst + " is scaled to fit.",
        external: "Only " + other + " is used, with the home screen. The built-in one is off.",
        primary: "Only the home screen is used. " + otherFirst + " is off.",
        extend: "The screens make one large desktop. The home screen stays on the built-in one, "
                + "and Switch screen, in the list of open apps, moves an app to the other. Drag the "
                + "external screen to the side where it stands, or choose it, press Enter and use the arrows."
    })

    spacing: 16

    Text {
        objectName: "displayScreens"
        width: parent.width
        wrapMode: Text.Wrap
        visible: Screens.list.length > 0
        textFormat: Text.PlainText
        text: Screens.list.map(screen => (screen.primary && Screens.external ? "Home screen: " : "") + screen.label
                                         + ", " + screen.width + " × " + screen.height).join("\n")
        color: Theme.text
        font.pixelSize: 16
        lineHeight: 1.3
    }
    Text {
        objectName: "displayOne"
        visible: !Screens.external
        width: parent.width
        wrapMode: Text.Wrap
        text: "One screen is connected. Connect a monitor or a TV to choose what it shows."
        color: Theme.muted
        font.pixelSize: 16
    }
    Options {
        objectName: "displayModes"
        visible: Screens.external
        width: parent.width
        title: "What the screens show"
        value: Screens.mode
        choices: [{ label: "Mirror screens", value: "mirror" },
                  { label: "Only " + display.other, value: "external" },
                  { label: "Only the home screen", value: "primary" },
                  { label: "Extend", value: "extend" }]
        onChosen: value => Screens.mode = value
    }
    Text {
        objectName: "displayHelp"
        visible: Screens.external
        width: parent.width
        wrapMode: Text.Wrap
        text: display.lid ? "The lid is closed, so only " + display.other + " is used."
                          : display.help[Screens.mode] ?? ""
        color: Theme.muted
        font.pixelSize: 15
    }
    ScreenArrangement {
        visible: Screens.external && Screens.mode === "extend" && !display.lid
        width: parent.width
        height: implicitHeight
    }
    Text {
        objectName: "displayProblem"
        visible: text !== ""
        width: parent.width
        wrapMode: Text.Wrap
        text: Screens.problem
        color: Theme.danger
        font.pixelSize: 16
    }
}
