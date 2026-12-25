pragma ComponentBehavior: Bound

import QtQuick
import "chats.js" as Chats

// The picture at the top of Settings, Squid: speech bubbles go to and fro between the
// chats and the squid, so that one sees that they all meet in one place. It moves only
// while it is shown, and never more than two small bubbles at a time.
Item {
    id: banner

    // Drawn for 900 × 288, and scaled.
    readonly property real unit: width / 900
    // Where each chat's icon is, as parts of the width and height: four to the left,
    // the rest to the right, in a zigzag.
    readonly property var spots: Chats.list.map((chat, i) => {
        const left = i < 4
        const row = left ? i : i - 4
        const rows = left ? 4 : Chats.list.length - 4
        return {
            key: chat.key, icon: chat.icon, color: chat.color, left: left,
            x: left ? (row % 2 === 0 ? 0.08 : 0.21) : (row % 2 === 0 ? 0.92 : 0.79),
            y: (row + 0.5) / rows * 0.84 + 0.08
        }
    })
    // What is said, in turn: a message comes in, and an answer goes out.
    readonly property var lines: [
        { key: "whatsapp", text: "How are you?", mine: false },
        { key: "whatsapp", text: "👍", mine: true },
        { key: "telegram", text: "Dinner at 7?", mine: false },
        { key: "telegram", text: "See you there", mine: true },
        { key: "slack", text: "Meeting moved to 3", mine: false },
        { key: "slack", text: "Thanks!", mine: true },
        { key: "messenger", text: "Happy birthday! 🎉", mine: false },
        { key: "messenger", text: "❤️", mine: true },
        { key: "discord", text: "Game tonight?", mine: false },
        { key: "discord", text: "I'm in", mine: true },
        { key: "googlemessages", text: "On my way", mine: false },
        { key: "googlemessages", text: "👋", mine: true },
        { key: "element", text: "Got the photos?", mine: false },
        { key: "element", text: "Lovely!", mine: true }
    ]
    property int next: 0
    property int nextBubble: 0

    function say() {
        const line = lines[next]
        next = (next + 1) % lines.length
        const index = spots.findIndex(spot => spot.key === line.key)
        if (index < 0)
            return
        const spot = spots[index]
        const bubble = bubbles.itemAt(nextBubble) as Bubble
        nextBubble = (nextBubble + 1) % bubbles.count
        // From the icon to the squid's edge, or back.
        const iconX = spot.x * width
        const iconY = spot.y * height
        const squidX = width / 2 + (spot.left ? -1 : 1) * squid.width * 0.42
        const squidY = height / 2 + (spot.y - 0.5) * squid.height * 0.5
        bubble.fly(line.text, line.mine, spot.color, index,
                   line.mine ? squidX : iconX, line.mine ? squidY : iconY,
                   line.mine ? iconX : squidX, line.mine ? iconY : squidY)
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
            // It reaches the squid, or the chat it was sent to, which nods.
            ScriptAction {
                script: {
                    if (bubble.mine)
                        (icons.itemAt(bubble.spot) as ChatSpot)?.nod()
                    else
                        squidNod.restart()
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
        source: "images/background-aurora.jpg"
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
        id: squid

        objectName: "squidPicture"
        anchors.centerIn: parent
        width: Math.round(parent.height * 0.74)
        height: width
        source: "images/apps/squid.png"
        sourceSize: Qt.size(256, 256)
        smooth: true

        SequentialAnimation {
            id: squidNod

            NumberAnimation {
                target: squid
                property: "scale"
                to: 1.06
                duration: 120
                easing.type: Easing.OutQuad
            }
            NumberAnimation {
                target: squid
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
        objectName: "squidBannerTimer"
        interval: 1500
        repeat: true
        triggeredOnStart: true
        running: banner.visible && banner.width > 0
                 && Qt.application.state === Qt.ApplicationActive
        onTriggered: banner.say()
    }
}
