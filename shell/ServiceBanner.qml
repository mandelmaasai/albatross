pragma ComponentBehavior: Bound

import QtQuick

// The picture of an app that gathers services, at the top of its welcome and its About:
// bubbles go to and fro between the services' icons and the app's picture in the middle,
// so that one sees that they all meet in one place. Squid's chats and the squid, or the
// email services and the envelope. It moves only while it is shown, and never more than
// two small bubbles at a time.
Item {
    id: banner

    // {key, icon, color}: the services, the first half to the left, the rest to the right.
    property var services: []
    // {key, text, mine}, said in turn: a message comes in, and an answer goes out.
    property var lines: []
    // The app's picture in the middle.
    property url center

    // Drawn for 900 × 288, and scaled.
    readonly property real unit: width / 900
    // Where each icon is, as parts of the width and height, in a zigzag on each side.
    readonly property int leftCount: Math.ceil(services.length / 2)
    readonly property var spots: services.map((service, i) => {
        const left = i < leftCount
        const row = left ? i : i - leftCount
        const rows = left ? leftCount : services.length - leftCount
        return {
            key: service.key, icon: service.icon, color: service.color, left: left,
            x: left ? (row % 2 === 0 ? 0.08 : 0.21) : (row % 2 === 0 ? 0.92 : 0.79),
            y: (row + 0.5) / rows * 0.84 + 0.08
        }
    })
    property int next: 0
    property int nextBubble: 0

    function say() {
        if (lines.length === 0)
            return
        const line = lines[next % lines.length]
        next = (next + 1) % lines.length
        const index = spots.findIndex(spot => spot.key === line.key)
        if (index < 0)
            return
        const spot = spots[index]
        const bubble = bubbles.itemAt(nextBubble) as Bubble
        nextBubble = (nextBubble + 1) % bubbles.count
        // From the icon to the edge of the picture in the middle, or back.
        const iconX = spot.x * width
        const iconY = spot.y * height
        const middleX = width / 2 + (spot.left ? -1 : 1) * middle.width * 0.42
        const middleY = height / 2 + (spot.y - 0.5) * middle.height * 0.5
        bubble.fly(line.text, line.mine, spot.color, index,
                   line.mine ? middleX : iconX, line.mine ? middleY : iconY,
                   line.mine ? iconX : middleX, line.mine ? iconY : middleY)
    }

    component Bubble: Rectangle {
        id: bubble

        property real cx
        property real cy
        property real fromX
        property real fromY
        property real toX
        property real toY
        property bool mine
        property int spot: -1

        function fly(text, mine, tint, spot, fromX, fromY, toX, toY) {
            words.text = text
            bubble.mine = mine
            bubble.spot = spot
            color = mine ? "white" : tint
            bubble.fromX = fromX
            bubble.fromY = fromY
            bubble.toX = toX
            bubble.toY = toY
            flight.restart()
        }

        x: cx - width / 2
        y: cy - height / 2
        width: words.implicitWidth + 24 * banner.unit
        height: words.implicitHeight + 12 * banner.unit
        radius: height / 2
        opacity: 0

        Text {
            id: words

            anchors.centerIn: parent
            color: bubble.mine ? "#1d2330" : "white"
            font.pixelSize: Math.max(12, Math.round(20 * banner.unit))
            textFormat: Text.PlainText
        }

        SequentialAnimation {
            id: flight

            ParallelAnimation {
                NumberAnimation {
                    target: bubble
                    property: "opacity"
                    from: 0
                    to: 1
                    duration: 160
                }
                NumberAnimation {
                    target: bubble
                    property: "scale"
                    from: 0.4
                    to: 1
                    duration: 260
                    easing.type: Easing.OutBack
                }
                NumberAnimation {
                    target: bubble
                    property: "cx"
                    from: bubble.fromX
                    to: bubble.toX
                    duration: 1300
                    easing.type: Easing.InOutCubic
                }
                NumberAnimation {
                    target: bubble
                    property: "cy"
                    from: bubble.fromY
                    to: bubble.toY
                    duration: 1300
                    easing.type: Easing.InOutCubic
                }
            }
            // It reaches the picture in the middle, or the service it was sent to, which nods.
            ScriptAction {
                script: {
                    if (bubble.mine)
                        (icons.itemAt(bubble.spot) as ChatSpot)?.nod()
                    else
                        middleNod.restart()
                }
            }
            ParallelAnimation {
                NumberAnimation {
                    target: bubble
                    property: "opacity"
                    to: 0
                    duration: 220
                }
                NumberAnimation {
                    target: bubble
                    property: "scale"
                    to: 0.6
                    duration: 220
                }
            }
        }
    }

    component ChatSpot: ServiceIcon {
        id: chatSpot

        required property var modelData

        function nod() {
            nodding.restart()
        }

        x: modelData.x * banner.width - width / 2
        y: modelData.y * banner.height - height / 2
        icon: modelData.icon
        size: Math.round(46 * banner.unit)

        SequentialAnimation {
            id: nodding

            NumberAnimation {
                target: chatSpot
                property: "scale"
                to: 1.18
                duration: 120
                easing.type: Easing.OutQuad
            }
            NumberAnimation {
                target: chatSpot
                property: "scale"
                to: 1
                duration: 220
                easing.type: Easing.OutBack
            }
        }
    }

    height: Math.round(width * 0.32)
    clip: true

    Image {
        anchors.fill: parent
        source: "images/background-mystic.jpg"
        sourceSize.width: 900
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
    }
    Rectangle {
        anchors.fill: parent
        color: "#59000000"
    }

    Repeater {
        id: icons

        model: banner.spots
        delegate: ChatSpot {}
    }

    Image {
        id: middle

        objectName: "bannerCenter"
        anchors.centerIn: parent
        width: Math.round(parent.height * 0.74)
        height: width
        source: banner.center
        sourceSize: Qt.size(256, 256)
        smooth: true

        SequentialAnimation {
            id: middleNod

            NumberAnimation {
                target: middle
                property: "scale"
                to: 1.06
                duration: 120
                easing.type: Easing.OutQuad
            }
            NumberAnimation {
                target: middle
                property: "scale"
                to: 1
                duration: 260
                easing.type: Easing.OutBack
            }
        }
    }

    Repeater {
        id: bubbles

        model: 3
        delegate: Bubble {}
    }

    Timer {
        objectName: "bannerTimer"
        interval: 1500
        repeat: true
        triggeredOnStart: true
        running: banner.visible && banner.width > 0 && !Theme.still
                 && Qt.application.state === Qt.ApplicationActive
        onTriggered: banner.say()
    }
}
