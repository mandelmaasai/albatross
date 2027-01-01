pragma ComponentBehavior: Bound

import QtQuick

// Welcome to Albatross, once after a profile's first login (Main.qml): a few choices
// one at a time. What is set already is left out, and Skip (or Esc)
// leaves the rest for Settings. The network and the regional settings are chosen in
// their own places: this steps aside (away), and goes on when one is home again.
FocusScope {
    id: first

    property string role: "owner"
    // Gone to choose something in its own place.
    property bool away: false
    // The steps that are shown, made when it begins, by their keys below.
    property var steps: []
    property int at: 0
    readonly property string step: steps[at] ?? ""
    readonly property bool last: at === steps.length - 1

    readonly property var words: ({
        welcome: { title: "Welcome to Albatross",
                   text: "Private, lightweight and simple. Here are a few choices to begin with. All of them are in Settings too." },
        network: { title: "Network", icon: "images/settings/internet.svg", button: "Choose a network",
                   text: "Connect to the internet, for the web, email and updates." },
        region: { title: "Language and time", icon: "images/settings/regional-settings.svg",
                  button: "Open Regional settings",
                  text: "Choose your time zone, your keyboard and the languages to check the spelling in." },
        accessibility: { title: "Accessibility", icon: "images/settings/accessibility.svg",
                         text: "Make Albatross easier to see, or calmer." },
        look: { title: "Background", icon: "images/settings/appearance.svg",
                text: "Choose a picture for your home screen." },
        home: { title: "Your home screen", icon: "images/settings/home.svg", text: "" }
    })
    readonly property var tips: [
        { keys: "Arrows", text: "move between your apps. Enter, or a press, opens one." },
        { keys: "Space", text: "opens the search, for apps, files and settings." },
        { keys: "Hold Esc", text: "takes you back, as does holding the albatross at the top left." },
        { keys: "?", text: "in each app has a tour and the user guide." }
    ]

    signal networkAsked()
    signal regionAsked()
    signal finished()

    // all: also what is set already.
    function begin(all) {
        const restricted = role === "restricted"
        const wanted = [
            ["welcome", true],
            ["network", !restricted && (all || !Status.online)],
            ["region", !restricted && (all || Prefs.keyboard === "")],
            ["accessibility", all || !(Prefs.highContrast || Prefs.reduceTransparency || Prefs.reduceMotion
                                       || Prefs.textSize !== 100)],
            ["look", all || Prefs.wallpaper === "mystic"],
            ["home", true]
        ]
        steps = wanted.filter(one => one[1]).map(one => one[0])
        at = 0
        away = false
        visible = true
        next.forceActiveFocus()
    }

    // Home again, after choosing something in its own place.
    function goOn() {
        if (!away)
            return
        away = false
        visible = true
        go(1)
    }

    function go(by) {
        at = Math.max(0, Math.min(steps.length - 1, at + by))
        next.forceActiveFocus()
    }

    function end() {
        visible = false
        away = false
        finished()
    }

    function leaveFor(key) {
        away = true
        visible = false
        if (key === "network")
            networkAsked()
        else
            regionAsked()
    }

    visible: false

    // Up and Down go through what can be chosen, as do the arrows on a controller.
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) {
            if (!event.isAutoRepeat)
                end()
        } else if ([Qt.Key_Up, Qt.Key_Down, Qt.Key_Left, Qt.Key_Right].includes(event.key)) {
            const forward = event.key === Qt.Key_Down || event.key === Qt.Key_Right
            const to = Window.activeFocusItem?.nextItemInFocusChain(forward)
            for (let item = to; item; item = item.parent) {
                if (item === first) {
                    to.forceActiveFocus()
                    break
                }
            }
        }
        event.accepted = true
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.scrim

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onWheel: wheel => wheel.accepted = true
        }
    }

    Rectangle {
        id: card

        objectName: "firstSteps"
        anchors.centerIn: parent
        width: Math.min(700, parent.width - 32)
        height: Math.min(parent.height - 32, content.implicitHeight + 64)
        radius: Theme.cardRadius
        color: Theme.panel
        border.color: Theme.line
        border.width: 2

        Shadow {}

        Column {
            id: content

            x: 32
            y: 32
            width: parent.width - 64
            spacing: 16

            Image {
                visible: first.step === "welcome"
                source: visible ? "images/logo-light.svg" : ""
                sourceSize: Qt.size(280 * Pixels.stage, 72 * Pixels.stage)
                width: 280
                height: 72
                fillMode: Image.PreserveAspectFit
                horizontalAlignment: Image.AlignLeft
            }
            Row {
                spacing: 14

                Image {
                    visible: first.step !== "welcome"
                    source: first.words[first.step]?.icon ?? ""
                    sourceSize: Qt.size(44 * Pixels.stage, 44 * Pixels.stage)
                    width: 44
                    height: 44
                }
                Text {
                    objectName: "firstTitle"
                    anchors.verticalCenter: parent.verticalCenter
                    text: first.words[first.step]?.title ?? ""
                    color: Theme.text
                    font.pixelSize: 26
                    font.bold: true
                }
            }
            Text {
                width: parent.width
                visible: text !== ""
                wrapMode: Text.Wrap
                text: first.step === "network" && Status.online ? "You are connected."
                                                               : first.words[first.step]?.text ?? ""
                color: Theme.label
                font.pixelSize: 18
            }
            BarButton {
                objectName: "firstOpen"
                visible: first.step === "network" || first.step === "region"
                text: first.words[first.step]?.button ?? ""
                onClicked: first.leaveFor(first.step)
            }
            AccessibilityChoices {
                visible: first.step === "accessibility"
                width: parent.width
                spacing: 12
            }
            Flow {
                visible: first.step === "look"
                width: parent.width
                spacing: 12

                Repeater {
                    // Read only when the step is shown.
                    model: first.step === "look" ? Prefs.backgrounds : []

                    delegate: PictureChoice {
                        required property var modelData

                        objectName: "first-" + modelData.value
                        text: modelData.label
                        source: "images/background-" + modelData.value + ".jpg"
                        checked: Prefs.wallpaper === modelData.value
                        onClicked: Prefs.wallpaper = modelData.value
                    }
                }
            }
            Column {
                visible: first.step === "home"
                width: parent.width
                spacing: 12

                Repeater {
                    model: first.tips

                    delegate: Row {
                        id: tip

                        required property var modelData

                        width: content.width
                        spacing: 14

                        Rectangle {
                            width: 104
                            height: 36
                            radius: 8
                            color: Theme.hover
                            border.color: Theme.edge
                            border.width: 1

                            Text {
                                anchors.centerIn: parent
                                text: tip.modelData.keys
                                color: Theme.text
                                font.pixelSize: 16
                                font.weight: Font.Medium
                            }
                        }
                        Text {
                            width: parent.width - x
                            anchors.verticalCenter: parent.verticalCenter
                            wrapMode: Text.Wrap
                            text: tip.modelData.text
                            color: Theme.label
                            font.pixelSize: 17
                        }
                    }
                }
            }
            Item {
                width: parent.width
                height: next.height + 8

                BarButton {
                    objectName: "firstSkip"
                    anchors.bottom: parent.bottom
                    visible: !first.last
                    text: "Skip"
                    onClicked: first.end()
                }
                Text {
                    objectName: "firstCount"
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.verticalCenter: next.parent.verticalCenter
                    text: (first.at + 1) + " of " + first.steps.length
                    color: Theme.muted
                    font.pixelSize: 15
                }
                Row {
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    spacing: 8

                    BarButton {
                        objectName: "firstBack"
                        visible: first.at > 0
                        text: "Back"
                        onClicked: first.go(-1)
                    }
                    BarButton {
                        id: next

                        objectName: "firstNext"
                        primary: true
                        text: first.last ? "Done" : "Next"
                        onClicked: first.last ? first.end() : first.go(1)
                    }
                }
            }
        }
    }
}
