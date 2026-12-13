pragma ComponentBehavior: Bound

import QtQuick

// One line written along a circle, clockwise. If it is too long for its stretch
// of the circle, it rolls past.
Item {
    id: arc

    property string text
    property point center
    property real radius: 100
    // Where the line may be, in degrees clockwise from the top.
    property real from: -50
    property real to: 62
    property int pixelSize: 26

    readonly property var letters: Array.from(text)
    // How far along the line each letter begins, and where the last one ends.
    readonly property var edges: {
        // advanceWidth() alone would not notice that the font has been set, and
        // measure the first line with a smaller one.
        const font = metrics.font
        const result = [0]
        let written = ""
        for (const letter of letters) {
            written += letter
            result.push(metrics.advanceWidth(written))
        }
        return result
    }
    readonly property real length: radius * (to - from) * Math.PI / 180
    readonly property real lineLength: edges[edges.length - 1]
    readonly property bool rolls: lineLength > length
    // How far the line has rolled.
    property real rolled: 0

    onTextChanged: {
        rolled = 0
        if (roll.running)
            roll.restart()
    }

    FontMetrics {
        id: metrics

        font.pixelSize: arc.pixelSize
    }

    SequentialAnimation {
        id: roll

        running: arc.rolls && arc.visible
        loops: Animation.Infinite
        onRunningChanged: {
            if (!running)
                arc.rolled = 0
        }

        PropertyAction { target: arc; property: "rolled"; value: 0 }
        PauseAnimation { duration: 1200 }
        NumberAnimation {
            target: arc
            property: "rolled"
            to: arc.lineLength - arc.length
            duration: Math.max(1, arc.lineLength - arc.length) * 20
        }
        PauseAnimation { duration: 1500 }
    }

    Repeater {
        model: arc.letters.length

        delegate: Text {
            required property int index

            // The middle of the letter, along the circle from where it may begin.
            readonly property real along: (arc.rolls ? -arc.rolled : (arc.length - arc.lineLength) / 2)
                                          + (arc.edges[index] + arc.edges[index + 1]) / 2
            readonly property real angle: arc.from + along / arc.radius * 180 / Math.PI

            visible: along >= 0 && along <= arc.length
            x: arc.center.x + arc.radius * Math.sin(angle * Math.PI / 180) - width / 2
            y: arc.center.y - arc.radius * Math.cos(angle * Math.PI / 180) - height / 2
            rotation: angle
            text: arc.letters[index] ?? ""
            textFormat: Text.PlainText
            color: "white"
            font.pixelSize: arc.pixelSize
            style: Text.Outline
            styleColor: "#90101828"
        }
    }
}
