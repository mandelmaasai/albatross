pragma ComponentBehavior: Bound

import QtQuick

// What the buttons of a game controller do in Albatross, under Settings, Controls:
// a controller in the middle, with lines from the buttons that matter to words
// beside it. The letters on the buttons are those of the kind of controller that
// is connected: Xbox, PlayStation or Nintendo.
Item {
    id: picture

    // xbox, playstation, nintendo or other.
    property string kind: "other"

    readonly property var all: ({
        xbox: { choose: "A", back: "B", top: "Y", left: "X", home: "Xbox button",
                chooseName: "A button", backName: "B button" },
        playstation: { choose: "✕", back: "○", top: "△", left: "□", home: "PS button",
                       chooseName: "Cross ✕", backName: "Circle ○" },
        nintendo: { choose: "B", back: "A", top: "X", left: "Y", home: "Home button",
                    chooseName: "B button", backName: "A button" },
        other: { choose: "", back: "", top: "", left: "", home: "Middle button",
                 chooseName: "Lower button", backName: "Right button" }
    })
    readonly property var names: all[kind] ?? all.other

    // Where the controller lies, and its buttons in its own drawing (260 by 180).
    readonly property real px: Math.round((width - 260) / 2)
    readonly property real py: 64
    readonly property point homeAt: Qt.point(130, 58)
    readonly property point chooseAt: Qt.point(192, 89)
    readonly property point backAt: Qt.point(209, 72)
    readonly property point topAt: Qt.point(192, 55)
    readonly property point leftAt: Qt.point(175, 72)
    readonly property point stickAt: Qt.point(68, 72)
    readonly property point padAt: Qt.point(100, 116)

    implicitHeight: py + 180 + 24

    Image {
        x: picture.px
        y: picture.py
        width: 260
        height: 180
        source: "images/settings/gamepad-picture.svg"
        sourceSize: Qt.size(260 * Pixels.stage, 180 * Pixels.stage)
    }

    // The three buttons that do something, in the colour of a choice.
    Repeater {
        model: [picture.homeAt, picture.chooseAt, picture.backAt]

        delegate: Rectangle {
            required property point modelData
            required property int index

            x: picture.px + modelData.x - width / 2
            y: picture.py + modelData.y - height / 2
            width: index === 0 ? 22 : 19
            height: width
            radius: width / 2
            color: Theme.aurora
        }
    }
    Repeater {
        model: [{ at: picture.chooseAt, glyph: picture.names.choose, on: true },
                { at: picture.backAt, glyph: picture.names.back, on: true },
                { at: picture.topAt, glyph: picture.names.top, on: false },
                { at: picture.leftAt, glyph: picture.names.left, on: false }]

        delegate: Text {
            required property var modelData

            x: picture.px + modelData.at.x - width / 2
            y: picture.py + modelData.at.y - height / 2
            text: modelData.glyph
            color: modelData.on ? Theme.onDark : Theme.label
            font.pixelSize: 11
            font.bold: true
        }
    }

    // The lines, from each button to its words.
    Canvas {
        id: lines

        anchors.fill: parent
        onPaint: {
            const c = getContext("2d")
            c.reset()
            c.strokeStyle = Theme.label
            c.fillStyle = Theme.label
            c.lineWidth = 1.5
            const at = p => ({ x: picture.px + p.x, y: picture.py + p.y })
            // From the edge of the button, so that its letter is seen.
            const line = (from, to, edge) => {
                const middle = at(from)
                const along = Math.hypot(to.x - middle.x, to.y - middle.y) || 1
                const a = { x: middle.x + (to.x - middle.x) * edge / along,
                            y: middle.y + (to.y - middle.y) * edge / along }
                c.beginPath()
                c.moveTo(a.x, a.y)
                c.lineTo(to.x, to.y)
                c.stroke()
                c.beginPath()
                c.arc(a.x, a.y, 2.5, 0, 2 * Math.PI)
                c.fill()
            }
            line(picture.homeAt, { x: picture.px + 130, y: home.y + home.height + 4 }, 12)
            line(picture.backAt, { x: back.x - 8, y: back.y + 12 }, 10)
            line(picture.chooseAt, { x: choose.x - 8, y: choose.y + 12 }, 10)
            line(picture.stickAt, { x: move.x + move.width + 8, y: move.y + 12 }, 0)
            line(picture.padAt, { x: move.x + move.width + 8, y: move.y + 12 }, 0)
        }
        Connections {
            target: picture

            function onWidthChanged() {
                lines.requestPaint()
            }
        }
    }

    // A name, and under it what to know of it.
    component Words: Column {
        property alias title: heading.text
        property alias detail: more.text
        property int align: Text.AlignLeft

        spacing: 2

        Text {
            id: heading

            width: parent.width
            horizontalAlignment: parent.align
            color: Theme.text
            font.pixelSize: 17
            font.bold: true
        }
        Text {
            id: more

            width: parent.width
            horizontalAlignment: parent.align
            wrapMode: Text.Wrap
            color: Theme.muted
            font.pixelSize: 14
        }
    }

    Words {
        id: home

        objectName: "gamepadHome"
        x: picture.px - 60
        width: 380
        align: Text.AlignHCenter
        title: "Open apps"
        detail: picture.names.home + ". Hold it in a game to come back here."
    }
    Words {
        id: back

        objectName: "gamepadBack"
        x: picture.px + 260 + 20
        y: picture.py + 36
        width: picture.width - x
        title: "Back"
        detail: picture.names.backName + ". Hold it to close."
    }
    Words {
        id: choose

        objectName: "gamepadChoose"
        x: picture.px + 260 + 20
        y: picture.py + 122
        width: picture.width - x
        title: "Choose"
        detail: picture.names.chooseName
    }
    Words {
        id: move

        objectName: "gamepadMove"
        x: 0
        y: picture.py + 70
        width: picture.px - 20
        align: Text.AlignRight
        title: "Move"
        detail: "Arrow pad or left stick"
    }
}
