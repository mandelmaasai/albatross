pragma ComponentBehavior: Bound

import QtQuick

// The app icons in a ring around the bird. Exactly one icon is highlighted.
Item {
    id: ring

    property var apps: []
    property int currentIndex: 0
    // Shown in the Tick Tock icon, and as a date when it is highlighted.
    property date now: new Date()
    readonly property bool onClock: apps.length > 0 && apps[currentIndex].icon === "clock"

    readonly property real centerX: width / 2
    readonly property real centerY: height / 2 + 20
    readonly property real radiusX: 330
    readonly property real radiusY: 250

    signal activated(var app)

    // The position of icon number i, clockwise from the top.
    function position(i) {
        const angle = 2 * Math.PI * i / apps.length
        return Qt.point(centerX + radiusX * Math.sin(angle),
                        centerY - radiusY * Math.cos(angle))
    }

    function wrap(i) {
        return (i + apps.length) % apps.length
    }

    // One step along the ring: 1 clockwise, -1 counterclockwise.
    function step(direction) {
        currentIndex = wrap(currentIndex + direction)
    }

    // Arrow key: go to the neighbor that lies furthest in the arrow's direction.
    // If neither neighbor lies that way, nothing happens.
    function move(dx, dy) {
        const here = position(currentIndex)
        let best = currentIndex
        let bestGain = 1
        for (const direction of [1, -1]) {
            const there = position(wrap(currentIndex + direction))
            const gain = (there.x - here.x) * dx + (there.y - here.y) * dy
            if (gain > bestGain + 0.01) {
                best = wrap(currentIndex + direction)
                bestGain = gain
            }
        }
        currentIndex = best
    }

    function activate() {
        activated(apps[currentIndex])
    }

    Rectangle {
        x: ring.centerX - width / 2
        y: ring.centerY - height / 2
        width: 170
        height: width
        radius: width / 2
        color: "#2affffff"
        border.color: "#b0d4e8ff"
        border.width: 2

        Image {
            anchors.centerIn: parent
            source: "images/bird.svg"
            sourceSize: Qt.size(112, 84)
        }
    }

    Text {
        x: ring.centerX - width / 2
        y: ring.centerY + 100
        text: ring.apps.length ? ring.apps[ring.currentIndex].name : ""
        color: "white"
        font.pixelSize: 26
        style: Text.Raised
        styleColor: "#80000000"
    }

    Timer {
        interval: 2000
        running: ring.visible
        repeat: true
        onTriggered: ring.now = new Date()
    }

    Text {
        objectName: "dateLabel"
        x: ring.centerX - width / 2
        y: ring.centerY + 134
        visible: ring.onClock
        text: ring.now.toLocaleDateString(Qt.locale("en_GB"), "dddd d MMMM")
        color: "white"
        font.pixelSize: 19
        style: Text.Raised
        styleColor: "#80000000"
    }

    Repeater {
        model: ring.apps

        delegate: Rectangle {
            id: bubble

            required property int index
            required property var modelData

            readonly property bool selected: index === ring.currentIndex

            objectName: "app-" + modelData.name
            readonly property point place: ring.position(index)

            x: place.x - width / 2
            y: place.y - height / 2
            width: 84
            height: width
            radius: width / 2
            color: selected ? "#66ffffff" : "#33ffffff"
            border.color: selected ? "#8fc4ff" : "#40ffffff"
            border.width: selected ? 4 : 1
            scale: selected ? 1.18 : 1

            Behavior on scale { NumberAnimation { duration: 90 } }

            readonly property bool isClock: modelData.icon === "clock"

            Image {
                anchors.centerIn: parent
                visible: !bubble.isClock
                source: bubble.isClock ? "" : "images/apps/" + bubble.modelData.icon
                sourceSize: Qt.size(56, 56)
            }

            // The Tick Tock icon shows the time itself.
            Rectangle {
                anchors.centerIn: parent
                visible: bubble.isClock
                width: 60
                height: width
                radius: width / 2
                color: "#454b66"

                Column {
                    anchors.centerIn: parent

                    Text {
                        objectName: bubble.isClock ? "timeLabel" : ""
                        anchors.horizontalCenter: parent.horizontalCenter
                        // "AP" makes Qt count twelve hours; only the digits are kept here.
                        text: Prefs.clock24 ? Qt.formatTime(ring.now, "HH:mm")
                                            : Qt.formatTime(ring.now, "h:mm AP").split(" ")[0]
                        color: "white"
                        font.pixelSize: 18
                        font.bold: true
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: !Prefs.clock24
                        text: ring.now.getHours() < 12 ? "AM" : "PM"
                        color: "white"
                        font.pixelSize: 11
                    }
                }
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                // Only when the mouse moves, so that a mouse at rest does not
                // take the highlight away from the keyboard.
                onPositionChanged: ring.currentIndex = bubble.index
                onClicked: {
                    ring.currentIndex = bubble.index
                    ring.activate()
                }
            }
        }
    }
}
