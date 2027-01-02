pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// A small moving picture beside a part of the user guide (guide.js): how it looks and
// what to press, such as Esc held until the circle closes, or Space opening the search.
// Each plays in a loop from one clock, t, which goes from 0 to 1. With Reduce motion
// it stands still at the moment that shows the most, and it moves only while seen.
Rectangle {
    id: show

    // What is shown: "ring", "space", "drag", "bird", "esc", "switch", "arrows",
    // "touch", "wave", "formula", "tick", "star", "trash", "bigger", "ask" or "pictures".
    property string kind: "pictures"
    // Pictures for "pictures", "drag" and "star".
    property var pictures: []
    // The formula written in "formula".
    property string formula: "=A1+A2"
    // The assistant in "ask", whose picture is the first of pictures.
    property string assistant: "Claude"
    // Whether it may move now: the guide is open.
    property bool moving: true
    // How long one round takes.
    property int period: 4000
    property real t: 0.6
    readonly property bool playing: moving && visible && !Theme.still && kind !== "pictures"

    // How far t has come between a and b: 0 before, 1 after.
    function seg(a: real, b: real): real {
        return Math.max(0, Math.min(1, (t - a) / (b - a)))
    }
    // Softly in and out.
    function ease(x: real): real {
        return x * x * (3 - 2 * x)
    }
    function during(a: real, b: real): bool {
        return t >= a && t < b
    }

    width: 180
    height: 112
    radius: 14
    color: Theme.mark
    border.color: Theme.edge
    border.width: 1
    clip: true
    Accessible.ignored: true

    NumberAnimation on t {
        from: 0
        to: 1
        duration: show.period
        loops: Animation.Infinite
        running: show.playing
        onRunningChanged: if (!running) show.t = 0.6
    }

    // A key of a keyboard, pressed down or not.
    component Key: Rectangle {
        id: key

        property string label
        property bool down: false

        width: Math.max(34, face.implicitWidth + 18)
        height: 30
        radius: 7
        color: down ? Theme.accentSoft : "#ffffff"
        border.color: down ? Theme.forest : Theme.edge
        border.width: down ? 2 : 1
        transform: Translate { y: key.down ? 3 : 0 }

        // Its side, which is hidden when it is pressed.
        Rectangle {
            z: -1
            y: 3
            width: parent.width
            height: parent.height
            radius: parent.radius
            color: Theme.edge
            visible: !key.down
        }
        Text {
            id: face

            anchors.centerIn: parent
            text: key.label
            color: Theme.text
            font.pixelSize: 13
            font.bold: true
        }
    }

    // A fingertip, with a ring that widens when it presses.
    component Finger: Item {
        id: finger

        property bool pressing: false
        // 0 to 1: a hold, as a ring that closes.
        property real held: 0

        width: 26
        height: 26

        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: Qt.rgba(Theme.forest.r, Theme.forest.g, Theme.forest.b, finger.pressing ? 0.55 : 0.35)
            border.color: "#ffffff"
            border.width: 2
            scale: finger.pressing ? 0.85 : 1
        }
        Shape {
            anchors.fill: parent
            anchors.margins: -5
            visible: finger.held > 0
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: Theme.forest
                strokeWidth: 3
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap

                PathAngleArc {
                    centerX: 18
                    centerY: 18
                    radiusX: 16
                    radiusY: 16
                    startAngle: -90
                    sweepAngle: 360 * finger.held
                }
            }
        }
    }

    // The bird of Albatross, as the albatross button draws it.
    component Bird: Rectangle {
        property int size: 30

        width: size
        height: size
        radius: size / 2
        color: Theme.night

        Image {
            anchors.centerIn: parent
            source: "images/bird.svg"
            sourceSize: Qt.size(parent.size * 0.62 * Pixels.stage, parent.size * 0.62 * Pixels.stage)
            width: parent.size * 0.62
            height: parent.size * 0.62
        }
    }

    // An app's picture in a round tile, as in the ring.
    component Tile: Rectangle {
        id: tile

        property string picture
        property bool chosen: false

        width: 26
        height: 26
        radius: 13
        color: "#ffffff"
        border.color: chosen ? Theme.focus : Theme.edge
        border.width: chosen ? 3 : 1

        Image {
            anchors.centerIn: parent
            source: tile.picture
            sourceSize: Qt.size(width * Pixels.stage, height * Pixels.stage)
            width: Math.round(tile.width * 0.68)
            height: width
        }
    }

    Loader {
        anchors.fill: parent
        sourceComponent: ({
            ring: ring, space: space, drag: drag, bird: bird, esc: esc, "switch": switching,
            arrows: arrows, touch: touch, wave: wave, formula: formula, tick: tick, star: star,
            trash: trash, bigger: bigger, ask: ask
        })[show.kind] ?? pictures
    }

    // The apps around the bird: the ring goes from one to the next, and one opens.
    Component {
        id: ring

        Item {
            id: ringPic

            readonly property var apps: ["images/apps/inks.png", "images/apps/cells.png",
                "images/apps/email.png", "images/apps/squid.png", "images/apps/ondeck.png",
                "images/apps/folders.png"]
            readonly property int chosen: Math.min(3, Math.floor(show.seg(0.05, 0.7) * 4))

            Bird {
                anchors.centerIn: parent
                size: 36
            }
            Repeater {
                model: ringPic.apps

                delegate: Tile {
                    required property string modelData
                    required property int index
                    readonly property real angle: -Math.PI / 2 + index * Math.PI / 3

                    x: 90 + 64 * Math.cos(angle) - width / 2
                    y: 56 + 40 * Math.sin(angle) - height / 2
                    picture: modelData
                    chosen: index === ringPic.chosen
                    scale: chosen && show.t > 0.75 ? 1 + 0.35 * Math.sin(Math.PI * show.seg(0.75, 0.95)) : 1
                }
            }
        }
    }

    // Space on the home screen: the search comes, and finds what is written.
    Component {
        id: space

        Item {
            id: spacePic

            readonly property string written: "inks".substring(0, Math.floor(show.seg(0.35, 0.6) * 5))

            Rectangle {
                x: 20
                y: 14 - 8 * (1 - show.ease(show.seg(0.2, 0.32)))
                width: 140
                height: 28
                radius: 14
                color: "#ffffff"
                border.color: Theme.focus
                border.width: 2
                opacity: show.seg(0.2, 0.32)

                Image {
                    x: 9
                    anchors.verticalCenter: parent.verticalCenter
                    source: "images/search.svg"
                    sourceSize: Qt.size(14 * Pixels.stage, 14 * Pixels.stage)
                    width: 14
                    height: 14
                }
                Text {
                    id: words

                    x: 30
                    anchors.verticalCenter: parent.verticalCenter
                    text: spacePic.written
                    color: Theme.text
                    font.pixelSize: 13
                }
                Rectangle {
                    x: words.x + words.implicitWidth + 1
                    anchors.verticalCenter: parent.verticalCenter
                    width: 1.5
                    height: 14
                    color: Theme.text
                    visible: Math.floor(show.t * 16) % 2 === 0
                }
            }
            Tile {
                x: 24
                y: 48
                picture: "images/apps/inks.png"
                opacity: show.seg(0.62, 0.72)
                chosen: show.t > 0.75
            }
            Key {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 72
                width: 96
                label: "Space"
                down: show.during(0.08, 0.2)
            }
        }
    }

    // An icon held, then moved onto another: they become a group.
    Component {
        id: drag

        Item {
            id: dragPic

            readonly property string first: show.pictures[0] ?? "images/apps/inks.png"
            readonly property string second: show.pictures[1] ?? "images/apps/cells.png"
            readonly property real along: show.ease(show.seg(0.35, 0.62))

            Tile {
                id: target

                x: 118
                y: 38
                width: 34
                height: 34
                radius: 17
                picture: dragPic.second
                chosen: show.t > 0.55 && show.t < 0.72
            }
            Tile {
                id: moved

                x: 28 + 90 * dragPic.along
                y: 38
                width: 34
                height: 34
                radius: 17
                picture: dragPic.first
                scale: show.t > 0.3 && show.t < 0.7 ? 1.12 : 1
                opacity: show.t > 0.72 ? 0 : 1
            }
            Finger {
                x: moved.x + 18
                y: moved.y + 18
                pressing: show.during(0.05, 0.7)
                held: show.t < 0.35 ? show.seg(0.05, 0.3) : 0
                opacity: show.t < 0.72 ? 1 : 0
            }
            // The two together.
            Rectangle {
                x: 110
                y: 30
                width: 50
                height: 50
                radius: 16
                color: Theme.accentSoft
                border.color: Theme.forest
                opacity: show.seg(0.72, 0.8)
                scale: 0.8 + 0.2 * show.seg(0.72, 0.8)

                Row {
                    anchors.centerIn: parent
                    spacing: 2

                    Repeater {
                        model: [dragPic.first ?? "", dragPic.second ?? ""]

                        delegate: Image {
                            required property string modelData

                            source: modelData
                            sourceSize: Qt.size(18 * Pixels.stage, 18 * Pixels.stage)
                            width: 18
                            height: 18
                        }
                    }
                }
            }
        }
    }

    // By the bird: volume, network, Settings and power, one after another.
    Component {
        id: bird

        Item {
            id: birdPic

            readonly property var buttons: ["images/volume.svg", "images/network/wifi-3.svg",
                "images/gear.svg", "images/power/shutdown.svg"]
            readonly property int chosen: Math.min(3, Math.floor(show.seg(0.55, 0.95) * 4))

            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 74
                width: 76
                height: 76
                radius: 38
                color: Theme.night

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 10
                    source: "images/bird.svg"
                    sourceSize: Qt.size(26 * Pixels.stage, 26 * Pixels.stage)
                    width: 26
                    height: 26
                }
            }
            Repeater {
                model: birdPic.buttons

                delegate: Rectangle {
                    required property string modelData
                    required property int index
                    readonly property real angle: Math.PI + (index + 0.5) * Math.PI / 4

                    x: 90 + 62 * Math.cos(angle) - width / 2
                    y: 92 + 62 * Math.sin(angle) - height / 2
                    width: 28
                    height: 28
                    radius: 14
                    color: "#ffffff"
                    border.color: index === birdPic.chosen && show.t > 0.55 ? Theme.focus : Theme.edge
                    border.width: index === birdPic.chosen && show.t > 0.55 ? 3 : 1
                    opacity: show.seg(0.08 + index * 0.1, 0.16 + index * 0.1)
                    scale: 0.6 + 0.4 * opacity

                    Image {
                        anchors.centerIn: parent
                        source: parent.modelData
                        sourceSize: Qt.size(16 * Pixels.stage, 16 * Pixels.stage)
                        width: 16
                        height: 16
                    }
                }
            }
        }
    }

    // Esc held, or the albatross: the circle closes, and the app goes, back home.
    Component {
        id: esc

        Item {
            id: escPic

            readonly property real closing: show.seg(0.12, 0.6)

            // The app, which goes when the circle has closed.
            Rectangle {
                x: 74
                y: 12
                width: 94
                height: 88
                radius: 10
                color: "#ffffff"
                border.color: Theme.edge
                opacity: 1 - show.seg(0.62, 0.75)
                scale: 1 - 0.3 * show.seg(0.62, 0.75)

                Rectangle {
                    width: parent.width
                    height: 24
                    radius: 10
                    color: Theme.forest
                }
                Repeater {
                    model: 3

                    delegate: Rectangle {
                        required property int index

                        x: 10
                        y: 36 + index * 14
                        width: 74 - index * 16
                        height: 6
                        radius: 3
                        color: Theme.edge
                    }
                }
            }
            // Home, behind it.
            Bird {
                x: 104
                y: 38
                size: 34
                opacity: show.seg(0.7, 0.8)
            }
            // The albatross at the top left of the app, with its circle.
            Rectangle {
                x: 66
                y: 4
                width: 30
                height: 30
                radius: 15
                color: Theme.night
                opacity: 1 - show.seg(0.62, 0.75)

                Image {
                    anchors.centerIn: parent
                    source: "images/bird.svg"
                    sourceSize: Qt.size(18 * Pixels.stage, 18 * Pixels.stage)
                    width: 18
                    height: 18
                }
                Shape {
                    anchors.fill: parent
                    anchors.margins: -4
                    visible: show.t > 0.12
                    preferredRendererType: Shape.CurveRenderer

                    ShapePath {
                        strokeColor: Theme.focus
                        strokeWidth: 3
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap

                        PathAngleArc {
                            centerX: 19
                            centerY: 19
                            radiusX: 17
                            radiusY: 17
                            startAngle: -90
                            sweepAngle: 360 * escPic.closing
                        }
                    }
                }
            }
            Key {
                x: 12
                y: 44
                label: "Esc"
                down: show.during(0.1, 0.6)
            }
            Text {
                x: 10
                y: 82
                text: show.during(0.1, 0.6) ? "Hold…" : ""
                color: Theme.label
                font.pixelSize: 12
            }
        }
    }

    // Alt+Tab: the list of open apps, and each Tab goes one further.
    Component {
        id: switching

        Item {
            id: switchingPic

            readonly property int at: show.t < 0.3 ? 0 : show.t < 0.5 ? 1 : 2

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 12
                spacing: 8
                opacity: show.seg(0.1, 0.18)

                Repeater {
                    model: ["images/apps/inks.png", "images/apps/email.png", "images/apps/squid.png"]

                    delegate: Rectangle {
                        required property string modelData
                        required property int index

                        width: 44
                        height: 44
                        radius: 10
                        color: "#ffffff"
                        border.color: index === switchingPic.at ? Theme.focus : Theme.edge
                        border.width: index === switchingPic.at ? 3 : 1

                        Image {
                            anchors.centerIn: parent
                            source: parent.modelData
                            sourceSize: Qt.size(26 * Pixels.stage, 26 * Pixels.stage)
                            width: 26
                            height: 26
                        }
                    }
                }
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 70
                spacing: 8

                Key {
                    label: "Alt"
                    down: show.during(0.08, 0.85)
                }
                Key {
                    width: 52
                    label: "Tab"
                    down: show.during(0.12, 0.2) || show.during(0.32, 0.4) || show.during(0.52, 0.6)
                }
            }
        }
    }

    // The arrows move the ring, and Enter chooses.
    Component {
        id: arrows

        Item {
            id: arrowsPic

            readonly property int at: show.t < 0.25 ? 0 : show.t < 0.45 ? 1 : 2
            readonly property bool chosen: show.t > 0.68

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 12
                spacing: 10

                Repeater {
                    model: 3

                    delegate: Rectangle {
                        required property int index

                        width: 40
                        height: 34
                        radius: 9
                        color: index === 2 && arrowsPic.chosen ? Theme.accentSoft : "#ffffff"
                        border.color: index === arrowsPic.at ? Theme.focus : Theme.edge
                        border.width: index === arrowsPic.at ? 3 : 1
                    }
                }
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 66
                spacing: 6

                Key {
                    label: "←"
                }
                Key {
                    label: "→"
                    down: show.during(0.2, 0.28) || show.during(0.4, 0.48)
                }
                Key {
                    label: "Enter"
                    down: show.during(0.62, 0.72)
                }
            }
        }
    }

    // A press chooses, a drag scrolls, and a hold gives more choices.
    Component {
        id: touch

        Item {
            id: touchPic

            readonly property real scrolled: 18 * show.ease(show.seg(0.35, 0.6))

            Item {
                x: 30
                y: 10
                width: 120
                height: 92
                clip: true

                Column {
                    y: -touchPic.scrolled
                    spacing: 6

                    Repeater {
                        model: 6

                        delegate: Rectangle {
                            required property int index

                            width: 120
                            height: 20
                            radius: 6
                            color: index === 0 && show.during(0.1, 0.3) ? Theme.accentSoft : "#ffffff"
                            border.color: Theme.edge
                        }
                    }
                }
            }
            // More choices, after the hold.
            Rectangle {
                x: 84
                y: 46
                width: 70
                height: 44
                radius: 8
                color: "#ffffff"
                border.color: Theme.edge
                opacity: show.seg(0.86, 0.9)

                Column {
                    anchors.centerIn: parent
                    spacing: 6

                    Repeater {
                        model: 3

                        delegate: Rectangle {
                            width: 46
                            height: 5
                            radius: 2.5
                            color: Theme.edge
                        }
                    }
                }
            }
            Finger {
                x: 70
                y: show.t < 0.3 ? 14 : show.t < 0.35 ? 58 : 58 - 30 * show.ease(show.seg(0.35, 0.6))
                pressing: show.during(0.1, 0.22) || show.during(0.35, 0.6) || show.during(0.66, 0.86)
                held: show.t > 0.66 && show.t < 0.86 ? show.seg(0.66, 0.84) : 0
                opacity: show.t > 0.05 && show.t < 0.92 ? 1 : 0
            }
        }
    }

    // A word that may be misspelt gets a wavy line, and a hold suggests another.
    Component {
        id: wave

        Item {
            id: wavePic

            readonly property bool fixed: show.t > 0.72

            Row {
                x: 18
                y: 28
                spacing: 6

                Text {
                    text: "I"
                    color: Theme.text
                    font.pixelSize: 20
                }
                Item {
                    width: word.implicitWidth
                    height: word.implicitHeight

                    Text {
                        id: word

                        text: wavePic.fixed ? "receive" : "recieve"
                        color: Theme.text
                        font.pixelSize: 20
                    }
                    Item {
                        y: parent.height - 2
                        width: parent.width * show.seg(0.05, 0.25)
                        height: 6
                        clip: true
                        visible: !wavePic.fixed

                        Image {
                            width: word.implicitWidth
                            height: 6
                            source: "images/spell-wave.svg"
                            fillMode: Image.TileHorizontally
                        }
                    }
                }
                Text {
                    text: "it"
                    color: Theme.text
                    font.pixelSize: 20
                }
            }
            // The suggestion.
            Rectangle {
                x: 36
                y: 64
                width: 88
                height: 30
                radius: 8
                color: show.during(0.6, 0.72) ? Theme.accentSoft : "#ffffff"
                border.color: Theme.edge
                opacity: show.t > 0.45 && show.t < 0.72 ? 1 : 0

                Text {
                    anchors.centerIn: parent
                    text: "receive"
                    color: Theme.text
                    font.pixelSize: 14
                    font.bold: true
                }
            }
            Finger {
                x: 60
                y: show.t < 0.55 ? 30 : 66
                pressing: show.during(0.28, 0.45) || show.during(0.6, 0.7)
                held: show.t > 0.28 && show.t < 0.45 ? show.seg(0.28, 0.43) : 0
                opacity: show.t > 0.26 && show.t < 0.72 ? 1 : 0
            }
        }
    }

    // A formula is written in a cell, and the cell shows what it comes to.
    Component {
        id: formula

        Item {
            id: formulaPic

            readonly property string typed: show.formula.substring(
                0, Math.ceil(show.seg(0.12, 0.5) * show.formula.length))
            readonly property bool done: show.t > 0.6

            Grid {
                x: 20
                y: 12
                columns: 2
                Repeater {
                    model: [" ", "A", "1", "2", "2", "3", "3", ""]

                    delegate: Rectangle {
                        required property string modelData
                        required property int index
                        readonly property bool head: index < 2 || index % 2 === 0
                        readonly property bool last: index === 7

                        width: index % 2 === 0 ? 24 : 116
                        height: 22
                        color: head ? Theme.accentSoft : last && formulaPic.done ? "#fff6d6" : "#ffffff"
                        border.color: last ? Theme.focus : Theme.edge
                        border.width: last ? 2 : 1

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            x: parent.head ? (parent.width - implicitWidth) / 2 : parent.width - implicitWidth - 6
                            text: parent.last ? (formulaPic.done ? "5" : "") : parent.modelData
                            color: Theme.text
                            font.pixelSize: 12
                            font.bold: parent.head
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            x: 6
                            visible: parent.last && !formulaPic.done
                            text: formulaPic.typed
                            color: Theme.forest
                            font.pixelSize: 12
                            font.bold: true
                        }
                    }
                }
            }
        }
    }

    // A task ticked off moves to Complete.
    Component {
        id: tick

        Item {
            id: tickPic

            readonly property bool ticked: show.t > 0.3
            readonly property real gone: show.ease(show.seg(0.45, 0.7))

            Repeater {
                model: 2

                delegate: Rectangle {
                    required property int index

                    x: 14 + (index === 0 ? 40 * tickPic.gone : 0)
                    y: 16 + index * 34
                    width: 118
                    height: 26
                    radius: 7
                    color: "#ffffff"
                    border.color: Theme.edge
                    opacity: index === 0 ? 1 - tickPic.gone : 1

                    Rectangle {
                        x: 7
                        anchors.verticalCenter: parent.verticalCenter
                        width: 14
                        height: 14
                        radius: 4
                        color: parent.index === 0 && tickPic.ticked ? Theme.forest : "#ffffff"
                        border.color: Theme.forest
                        border.width: 2

                        Text {
                            anchors.centerIn: parent
                            text: "✓"
                            color: "#ffffff"
                            font.pixelSize: 10
                            visible: parent.parent.index === 0 && tickPic.ticked
                        }
                    }
                    Rectangle {
                        x: 28
                        anchors.verticalCenter: parent.verticalCenter
                        width: 70 - parent.index * 18
                        height: 6
                        radius: 3
                        color: Theme.edge
                    }
                }
            }
            Rectangle {
                x: 140
                y: 20
                width: 30
                height: 30
                radius: 15
                color: Theme.accentSoft
                border.color: Theme.forest
                scale: show.t > 0.68 && show.t < 0.8 ? 1.2 : 1

                Text {
                    anchors.centerIn: parent
                    text: show.t > 0.68 ? "1" : "0"
                    color: Theme.forest
                    font.pixelSize: 14
                    font.bold: true
                }
            }
            Text {
                x: 132
                y: 56
                text: "Complete"
                color: Theme.label
                font.pixelSize: 10
            }
        }
    }

    // A star turned on: the email goes to On Deck.
    Component {
        id: star

        Item {
            id: starPic

            readonly property bool on: show.t > 0.25
            readonly property real flying: show.ease(show.seg(0.4, 0.68))

            Rectangle {
                x: 12
                y: 40
                width: 110
                height: 32
                radius: 8
                color: "#ffffff"
                border.color: Theme.edge

                Image {
                    x: 6
                    anchors.verticalCenter: parent.verticalCenter
                    source: show.pictures[0] ?? "images/apps/email.png"
                    sourceSize: Qt.size(18 * Pixels.stage, 18 * Pixels.stage)
                    width: 18
                    height: 18
                }
                Rectangle {
                    x: 30
                    anchors.verticalCenter: parent.verticalCenter
                    width: 50
                    height: 6
                    radius: 3
                    color: Theme.edge
                }
                Text {
                    x: 88
                    anchors.verticalCenter: parent.verticalCenter
                    text: starPic.on ? "★" : "☆"
                    color: starPic.on ? "#d99a1e" : Theme.label
                    font.pixelSize: 18
                    scale: show.t > 0.25 && show.t < 0.35 ? 1.4 : 1
                }
            }
            // On its way.
            Text {
                x: 100 + 46 * starPic.flying
                y: 44 - 20 * Math.sin(Math.PI * starPic.flying)
                text: "★"
                color: "#d99a1e"
                font.pixelSize: 16
                visible: show.t > 0.4 && show.t < 0.7
            }
            Tile {
                x: 142
                y: 40
                width: 30
                height: 30
                radius: 15
                picture: "images/apps/ondeck.png"
                chosen: show.t > 0.68 && show.t < 0.85
                scale: chosen ? 1.15 : 1
            }
        }
    }

    // A file removed goes to the trash, and Put back brings it out again.
    Component {
        id: trash

        Item {
            id: trashPic

            readonly property real going: show.ease(show.seg(0.15, 0.45))
            readonly property real back: show.ease(show.seg(0.65, 0.9))
            readonly property real inside: going * (1 - back)

            Image {
                x: 28 + 92 * trashPic.inside
                y: 20 + 46 * trashPic.inside - 26 * Math.sin(Math.PI * trashPic.inside)
                source: "images/file.svg"
                sourceSize: Qt.size(30 * Pixels.stage, 30 * Pixels.stage)
                width: 30
                height: 30
                scale: 1 - 0.5 * trashPic.inside
                opacity: trashPic.inside > 0.95 ? 0 : 1
            }
            Image {
                x: 116
                y: 56
                source: "images/trash.svg"
                sourceSize: Qt.size(40 * Pixels.stage, 40 * Pixels.stage)
                width: 40
                height: 40
                scale: show.t > 0.43 && show.t < 0.52 ? 1.12 : 1
            }
            Text {
                x: 14
                y: 86
                text: show.t > 0.6 ? "Put back" : ""
                color: Theme.forest
                font.pixelSize: 13
                font.bold: true
            }
        }
    }

    // Larger text and clearer contrast.
    Component {
        id: bigger

        Item {
            id: biggerPic

            readonly property real grown: show.ease(show.seg(0.15, 0.45))
            readonly property bool strong: show.t > 0.6

            Rectangle {
                anchors.centerIn: parent
                width: 130
                height: 80
                radius: 10
                color: biggerPic.strong ? "#000000" : "#ffffff"
                border.color: Theme.edge

                Text {
                    anchors.centerIn: parent
                    text: "Aa"
                    color: biggerPic.strong ? "#ffffff" : Theme.label
                    font.pixelSize: Math.round(22 + 16 * biggerPic.grown)
                    font.bold: true
                }
            }
        }
    }

    // Ask: text is chosen in Inks, Ask is pressed, and the assistant's app opens with
    // the question written in, waiting to be sent.
    Component {
        id: ask

        Item {
            id: askPic

            readonly property string picture: show.pictures[0] ?? "images/assistants/claude.svg"
            readonly property real chosen: show.seg(0.08, 0.28)
            readonly property bool pressed: show.during(0.38, 0.46)
            readonly property real opened: show.ease(show.seg(0.5, 0.64))
            readonly property string question: "More formal: hej, vi ses"
            readonly property string written: question.substring(0, Math.floor(show.seg(0.62, 0.86) * (question.length + 1)))

            // The page, with a line chosen.
            Rectangle {
                x: 12
                y: 12
                width: 96
                height: 62
                radius: 6
                color: "#ffffff"
                border.color: Theme.edge

                Column {
                    x: 8
                    y: 9
                    spacing: 7

                    Rectangle { width: 74; height: 5; radius: 2; color: Theme.line }
                    Item {
                        width: 74
                        height: 12

                        Rectangle {
                            y: -1
                            width: 74 * askPic.chosen
                            height: 14
                            radius: 3
                            color: Theme.accentSoft
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: "hej, vi ses"
                            color: Theme.text
                            font.pixelSize: 11
                        }
                    }
                    Rectangle { width: 60; height: 5; radius: 2; color: Theme.line }
                }
            }
            // Ask, with the assistant's picture.
            Rectangle {
                x: 12
                y: 80
                width: askLabel.implicitWidth + 34
                height: 24
                radius: 12
                color: "#ffffff"
                border.color: show.t > 0.3 && show.t < 0.5 ? Theme.focus : Theme.edge
                border.width: show.t > 0.3 && show.t < 0.5 ? 2 : 1
                opacity: 0.4 + 0.6 * show.seg(0.24, 0.3)
                scale: askPic.pressed ? 0.92 : 1

                Image {
                    x: 5
                    anchors.verticalCenter: parent.verticalCenter
                    source: askPic.picture
                    sourceSize: Qt.size(16 * Pixels.stage, 16 * Pixels.stage)
                    width: 16
                    height: 16
                }
                Text {
                    id: askLabel

                    x: 26
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Ask " + show.assistant
                    color: Theme.text
                    font.pixelSize: 11
                    font.bold: true
                }
            }
            // The assistant's app, with the question written in and not yet sent.
            Rectangle {
                x: 100 + 20 * (1 - askPic.opened)
                y: 30
                width: 72
                height: 72
                radius: 8
                color: "#ffffff"
                border.color: Theme.edge
                opacity: askPic.opened

                Image {
                    x: 6
                    y: 6
                    source: askPic.picture
                    sourceSize: Qt.size(14 * Pixels.stage, 14 * Pixels.stage)
                    width: 14
                    height: 14
                }
                Rectangle {
                    x: 5
                    y: 30
                    width: parent.width - 10
                    height: 36
                    radius: 7
                    color: "#ffffff"
                    border.color: Theme.edge

                    Text {
                        x: 5
                        y: 4
                        width: parent.width - 10
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        text: askPic.written
                        color: Theme.text
                        font.pixelSize: 9
                    }
                    Rectangle {
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.margins: 3
                        width: 11
                        height: 11
                        radius: 6
                        color: Theme.forest
                        opacity: show.t > 0.86 ? 1 : 0.35
                    }
                }
            }
        }
    }

    // Pictures, which come one after another the first time they are seen, and stay.
    Component {
        id: pictures

        Item {
            id: picturesPic

            property real shown: Theme.still ? 1 : 0

            NumberAnimation on shown {
                from: 0
                to: 1
                duration: 900
                running: show.visible && !Theme.still
            }

            Row {
                anchors.centerIn: parent
                spacing: 14

                Repeater {
                    model: show.pictures

                    delegate: Image {
                        required property string modelData
                        required property int index
                        readonly property real size: show.pictures.length > 2 ? 40 : 52
                        readonly property real come: Math.max(0, Math.min(1, picturesPic.shown * 2.2 - index * 0.5))

                        source: modelData
                        sourceSize: Qt.size(size * Pixels.stage, size * Pixels.stage)
                        width: size
                        height: size
                        fillMode: Image.PreserveAspectFit
                        opacity: come
                        scale: 0.8 + 0.2 * show.ease(come)
                    }
                }
            }
        }
    }
}
