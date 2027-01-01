pragma ComponentBehavior: Bound

import QtQuick
import "welcome.js" as Welcomes

// The picture an app greets with when it is started: its name, what it is for, Take a
// tour and Skip. It comes each time, until "Don't show this again" is ticked
// (Prefs.quietWelcomes); not for a second document while the app is open. The words and buttons are part of the
// picture (images/welcome/, made from design/welcome/); what can be pressed lies over
// them, with the ring of the keyboard or gamepad around the one that is on. The logo
// was taken out of the picture and is put in the corner here, so that a narrow screen
// does not cut it off. An app without a picture of its own (Emails, Files and folders)
// gives its name, icon and words instead, which are drawn here in the same places over
// one of the backgrounds, darkened so that they can be read. Up and Down go between them, Enter (or A) chooses, Esc skips.
FocusScope {
    id: welcome

    // The picture, and the app's key in Prefs.quietWelcomes, such as "inks".
    property url picture
    property string app
    // For an app without a painted picture: what is drawn over the background.
    property string title: ""
    property string tagline: ""
    property url icon
    // "Don't show this again" is ticked.
    property bool never: false
    // Counted among the app's open documents, and whether as the first (welcome.js).
    property bool counted: false
    property bool first: false
    // The picture's own size, which everything on it is placed by, and where in it
    // the buttons are drawn: each picture has them a few pixels apart.
    readonly property size drawn: Qt.size(1672, 941)
    property rect tourPlace: Qt.rect(648, 658, 376, 88)
    property rect skipPlace: Qt.rect(782, 758, 108, 50)
    // The box to tick is 12 pixels in from its corner.
    property rect neverPlace: Qt.rect(664, 818, 336, 60)
    // Large enough to fill the window, but with at least 800 of its rows seen, which
    // hold all that is in it; the sides of a very wide window are then left dark.
    readonly property real zoom: Math.min(Math.max(width / drawn.width, height / drawn.height),
                                          height / 800)

    // Take a tour was chosen; or it was left without.
    signal tourWanted()
    signal dismissed()

    function count() {
        if (counted)
            return
        counted = true
        first = Welcomes.opened(app)
    }

    // When a document is opened: shown if it is the app's first, and not turned off.
    function showIfDue() {
        count()
        if (first)
            greet()
    }

    // Shown, unless turned off: for an app that knows itself when it is started.
    function greet() {
        if (Prefs.welcomeQuiet(app))
            return
        never = false
        visible = true
        tourSpot.forceActiveFocus()
    }

    function leave(tour) {
        if (!visible)
            return
        if (never)
            Prefs.quietWelcome(app)
        visible = false
        if (tour)
            tourWanted()
        else
            dismissed()
    }

    Component.onCompleted: count()
    Component.onDestruction: {
        if (counted)
            Welcomes.closed(app)
    }

    anchors.fill: parent
    visible: false
    z: 50
    clip: true

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) {
            if (!event.isAutoRepeat)
                welcome.leave(false)
        } else if (event.key === Qt.Key_Down || event.key === Qt.Key_Tab) {
            (tourSpot.activeFocus ? skipSpot : neverSpot).forceActiveFocus()
        } else if (event.key === Qt.Key_Up || event.key === Qt.Key_Backtab) {
            (neverSpot.activeFocus ? skipSpot : tourSpot).forceActiveFocus()
        }
        event.accepted = true
    }

    // Nothing beneath is pressed or pointed at while it is there.
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onWheel: wheel => wheel.accepted = true
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.night
    }

    // What can be pressed, over where the picture draws it: a light veil under the
    // pointer, and a ring when the keys are on it.
    component Spot: Item {
        id: spot

        property real round: height / 2
        property string name

        signal chosen()

        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: name
        Accessible.onPressAction: spot.chosen()

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                    || event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    spot.chosen()
                event.accepted = true
            }
        }

        Rectangle {
            anchors.fill: parent
            radius: spot.round
            color: Theme.onDark
            opacity: area.containsMouse ? 0.14 : 0
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -9
            radius: spot.round + 9
            color: "transparent"
            border.color: Theme.focusOnDark
            border.width: spot.activeFocus ? 6 : 0
        }
        MouseArea {
            id: area

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                spot.forceActiveFocus()
                spot.chosen()
            }
        }
    }

    // The picture at its own size, made larger or smaller as a whole, with the
    // buttons where it draws them. In the middle, from side to side and from top
    // to bottom.
    Item {
        id: frame

        width: welcome.drawn.width
        height: welcome.drawn.height
        x: (welcome.width - width * welcome.zoom) / 2
        y: (welcome.height - height * welcome.zoom) / 2
        scale: welcome.zoom
        transformOrigin: Item.TopLeft

        Image {
            id: picture

            objectName: "welcomePicture"
            anchors.fill: parent
            // Read only while it is shown, and not kept afterwards.
            source: welcome.visible ? welcome.picture : ""
            asynchronous: true
            cache: false
            smooth: true
            opacity: status === Image.Ready ? 1 : 0

            Behavior on opacity {
                NumberAnimation { duration: Theme.ms(260) }
            }
        }

        // What the painted pictures have in them, for an app that has none.
        Loader {
            anchors.fill: parent
            active: welcome.title !== "" && welcome.visible
            sourceComponent: Item {
                Rectangle {
                    anchors.fill: parent
                    gradient: Gradient {
                        GradientStop { position: 0; color: "#8006283b" }
                        GradientStop { position: 0.45; color: "#b306283b" }
                        GradientStop { position: 1; color: "#d906283b" }
                    }
                }
                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 124
                    width: 300
                    height: 300
                    source: welcome.icon
                    sourceSize: Qt.size(292, 292)
                    smooth: true
                }
                Text {
                    objectName: "welcomeName"
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 430
                    text: welcome.title
                    color: Theme.pine
                    font.pixelSize: 88
                    font.weight: Font.Medium
                }
                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 556
                    text: welcome.tagline
                    color: Theme.sand
                    font.pixelSize: 38
                }
                Rectangle {
                    x: welcome.tourPlace.x
                    y: welcome.tourPlace.y
                    width: welcome.tourPlace.width
                    height: welcome.tourPlace.height
                    radius: height / 2
                    color: Theme.action
                    border.color: Theme.mint
                    border.width: 3

                    Text {
                        anchors.centerIn: parent
                        text: "Take a tour  →"
                        color: Theme.onDark
                        font.pixelSize: 34
                        font.weight: Font.Medium
                    }
                }
                Text {
                    x: welcome.skipPlace.x + (welcome.skipPlace.width - width) / 2
                    y: welcome.skipPlace.y + (welcome.skipPlace.height - height) / 2
                    text: "Skip"
                    color: Theme.onDark
                    font.pixelSize: 28
                    font.weight: Font.Medium
                }
                Rectangle {
                    x: welcome.neverPlace.x + 12
                    y: welcome.neverPlace.y + 12
                    width: 36
                    height: 36
                    radius: 8
                    color: "transparent"
                    border.color: Theme.sand
                    border.width: 3
                }
                Text {
                    x: welcome.neverPlace.x + 62
                    y: welcome.neverPlace.y + (welcome.neverPlace.height - height) / 2
                    text: "Don't show this again"
                    color: Theme.onDark
                    font.pixelSize: 25
                }
            }
        }
        Spot {
            id: tourSpot

            objectName: "welcomeTour"
            x: welcome.tourPlace.x
            y: welcome.tourPlace.y
            width: welcome.tourPlace.width
            height: welcome.tourPlace.height
            name: "Take a tour"
            onChosen: welcome.leave(true)
        }
        Spot {
            id: skipSpot

            objectName: "welcomeSkip"
            x: welcome.skipPlace.x
            y: welcome.skipPlace.y
            width: welcome.skipPlace.width
            height: welcome.skipPlace.height
            round: 14
            name: "Skip"
            onChosen: welcome.leave(false)
        }
        Spot {
            id: neverSpot

            objectName: "welcomeNever"
            x: welcome.neverPlace.x
            y: welcome.neverPlace.y
            width: welcome.neverPlace.width
            height: welcome.neverPlace.height
            round: 14
            name: "Don't show this again"
            Accessible.role: Accessible.CheckBox
            Accessible.checkable: true
            Accessible.checked: welcome.never
            onChosen: welcome.never = !welcome.never

            // The tick, in the box that the picture draws.
            Rectangle {
                x: 12
                y: 12
                width: 36
                height: 36
                radius: 8
                visible: welcome.never
                color: Theme.accent
                border.color: Theme.sand
                border.width: 3

                Rectangle {
                    x: 8
                    y: 17
                    width: 10
                    height: 4
                    radius: 2
                    rotation: 45
                    color: Theme.onDark
                }
                Rectangle {
                    x: 12
                    y: 14
                    width: 18
                    height: 4
                    radius: 2
                    rotation: -50
                    color: Theme.onDark
                }
            }
        }
    }

    Image {
        x: Math.max(20, frame.x + 58 * welcome.zoom)
        y: Math.max(16, frame.y + 44 * welcome.zoom)
        source: "images/logo.svg"
        sourceSize.height: Math.round(76 * welcome.zoom)
    }
}
