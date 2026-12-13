pragma ComponentBehavior: Bound

import QtQuick

// The app icons in a ring around the bird. Exactly one icon is highlighted.
Item {
    id: ring

    property var apps: []
    // Unread chat messages, shown on the Squid icon.
    property int unread: 0
    // Things left to do, shown on the On Deck icon.
    property int onDeck: 0
    property int currentIndex: 0
    // Shown in the Tick Tock icon, and as a date when it is highlighted.
    property date now: new Date()
    readonly property bool onClock: apps.length > 0 && apps[currentIndex].icon === "clock"

    // The picture behind the home screen.
    property Image backdrop: null
    readonly property real centerX: width / 2
    readonly property real centerY: height / 2 + 20
    readonly property real radiusX: 330
    readonly property real radiusY: 250

    // An app with recent documents first shows them in small icons around
    // itself. The other apps move aside along the ring to make room.
    property bool fanOpen: false
    property int fanIndex: -1
    property var fanItems: []
    // The highlighted small icon, or -1 when the highlight is on the ring.
    property int fanCurrent: -1
    // From 0, closed, to 1, open.
    property real spread: fanOpen ? 1 : 0
    Behavior on spread { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
    readonly property real fanRadius: 115
    // The free angle on each side of the app whose documents are shown.
    readonly property real fanGap: 42 * Math.PI / 180

    signal activated(var app)
    signal recentRequested(int index)

    // Where the mouse pointer was last seen. Qt also reports a movement when an
    // icon moves under a pointer at rest, which must not move the highlight.
    property point pointer: Qt.point(-1, -1)

    function pointerMoved(item, x, y) {
        const there = item.mapToItem(ring, x, y)
        const moved = Math.abs(there.x - pointer.x) > 1 || Math.abs(there.y - pointer.y) > 1
        pointer = there
        return moved
    }

    // The position of icon number i, clockwise from the top.
    function position(i) {
        let angle = 2 * Math.PI * i / apps.length
        if (fanIndex >= 0 && i !== fanIndex) {
            const hub = 2 * Math.PI * fanIndex / apps.length
            const steps = wrap(i - fanIndex)
            const usual = 2 * Math.PI * steps / apps.length
            const aside = fanGap + (steps - 1) * (2 * Math.PI - 2 * fanGap) / (apps.length - 2)
            angle = hub + usual + spread * (aside - usual)
        }
        return Qt.point(centerX + radiusX * Math.sin(angle),
                        centerY - radiusY * Math.cos(angle))
    }

    // The position of small icon number i. The first one is up to the right.
    function fanPosition(i) {
        const hub = position(fanIndex)
        const angle = (45 + i * 72) * Math.PI / 180
        return Qt.point(hub.x + spread * fanRadius * Math.sin(angle),
                        hub.y - spread * fanRadius * Math.cos(angle))
    }

    function openFan(index, documents) {
        fanItems = [{ name: "New", path: "" }].concat(documents)
        fanIndex = index
        fanCurrent = 0
        fanOpen = true
    }

    function closeFan() {
        fanOpen = false
        fanCurrent = -1
    }

    function stepFan(direction) {
        fanCurrent = fanCurrent < 0 ? 0
                : (fanCurrent + direction + fanItems.length) % fanItems.length
    }

    // Arrow key among the small icons: go to the nearest one in that direction.
    function moveFan(dx, dy) {
        if (fanCurrent < 0) {
            fanCurrent = 0
            return
        }
        const here = fanPosition(fanCurrent)
        let best = fanCurrent
        let bestDistance = Infinity
        for (let i = 0; i < fanItems.length; ++i) {
            const there = fanPosition(i)
            const along = (there.x - here.x) * dx + (there.y - here.y) * dy
            const across = Math.abs((there.x - here.x) * dy) + Math.abs((there.y - here.y) * dx)
            if (i !== fanCurrent && along > 1 && along + 2 * across < bestDistance) {
                best = i
                bestDistance = along + 2 * across
            }
        }
        fanCurrent = best
    }

    function choose(i) {
        const app = Object.assign({}, apps[fanIndex], { document: fanItems[i].path })
        closeFan()
        activated(app)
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
        if (fanOpen && fanCurrent >= 0) {
            choose(fanCurrent)
            return
        }
        const wasHub = fanOpen && currentIndex === fanIndex
        closeFan()
        if (wasHub)
            return
        if (apps[currentIndex].recent)
            recentRequested(currentIndex)
        else
            activated(apps[currentIndex])
    }

    // A click beside the icons closes the small ones.
    MouseArea {
        anchors.fill: parent
        enabled: ring.fanOpen
        onClicked: ring.closeFan()
    }

    // The background behind the logo, blurred.
    Frost {
        objectName: "frost"
        x: ring.centerX - width / 2
        y: ring.centerY - height / 2
        width: 170
        height: width
        backdrop: ring.backdrop
        // An address is read as it was written, so it is completed here.
        source: ring.backdrop ? Qt.resolvedUrl(ring.backdrop.source) : ""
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
            objectName: "logo"
            source: "images/logo.svg"
            // Leaves the same grey edge as around the icons.
            sourceSize: Qt.size(154, 154)
        }
    }

    Text {
        x: ring.centerX - width / 2
        y: ring.centerY + 100
        width: Math.min(implicitWidth, 300)
        elide: Text.ElideMiddle
        text: ring.fanCurrent >= 0
              ? (ring.fanItems[ring.fanCurrent].path === "" ? ring.apps[ring.fanIndex].newLabel
                                                          : ring.fanItems[ring.fanCurrent].name)
              : ring.apps.length ? ring.apps[ring.currentIndex].name : ""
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

            readonly property bool selected: index === ring.currentIndex && ring.fanCurrent < 0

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
                // Fills the circle, leaving a grey rim.
                readonly property int size: bubble.modelData.size ?? 70
                sourceSize: Qt.size(size, size)
            }

            // The Tick Tock icon shows the time itself.
            Rectangle {
                anchors.centerIn: parent
                visible: bubble.isClock
                width: 70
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

            Rectangle {
                readonly property bool isChat: bubble.modelData.view === "chat"
                readonly property bool isDeck: bubble.modelData.view === "ondeck"
                // Unread chats on Squid, and what is left to do on On Deck.
                readonly property int number: isChat ? ring.unread : isDeck ? ring.onDeck : 0

                objectName: isChat ? "unreadBadge" : isDeck ? "deckBadge" : ""
                visible: number > 0
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.rightMargin: -4
                anchors.topMargin: -4
                width: Math.max(30, count.implicitWidth + 14)
                height: 30
                radius: 15
                color: "#1877f2"
                border.color: "white"
                border.width: 2

                Text {
                    id: count

                    objectName: parent.isChat ? "unreadCount" : parent.isDeck ? "deckCount" : ""
                    anchors.centerIn: parent
                    text: parent.number > 99 ? "99+" : parent.number
                    color: "white"
                    font.pixelSize: 17
                    font.bold: true
                }
            }

            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                // Only when the mouse moves, so that a mouse at rest does not
                // take the highlight away from the keyboard.
                onPositionChanged: mouse => {
                    if (!ring.pointerMoved(this, mouse.x, mouse.y))
                        return
                    ring.currentIndex = bubble.index
                    ring.fanCurrent = -1
                }
                onClicked: mouse => {
                    ring.pointerMoved(this, mouse.x, mouse.y)
                    ring.currentIndex = bubble.index
                    ring.fanCurrent = -1
                    ring.activate()
                }
            }
        }
    }

    // The small icons: a new document and the latest ones.
    Repeater {
        model: ring.fanItems

        delegate: Rectangle {
            id: small

            required property int index
            required property var modelData

            readonly property bool selected: index === ring.fanCurrent
            readonly property bool isNew: modelData.path === ""
            readonly property point place: ring.fanIndex >= 0 ? ring.fanPosition(index)
                                                             : Qt.point(0, 0)

            objectName: isNew ? "fan-new" : "fan-" + (index - 1)
            x: place.x - width / 2
            y: place.y - height / 2
            width: 60
            height: width
            radius: width / 2
            visible: ring.spread > 0
            enabled: ring.fanOpen
            opacity: ring.spread
            color: selected ? "#e65c74ad" : "#e6445a8c"
            border.color: selected ? "#8fc4ff" : "#80ffffff"
            border.width: selected ? 4 : 1
            scale: selected ? 1.18 : 1

            Behavior on scale { NumberAnimation { duration: 90 } }

            Text {
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -2
                visible: small.isNew
                text: "+"
                color: "white"
                font.pixelSize: 36
            }
            Image {
                anchors.centerIn: parent
                visible: !small.isNew
                source: ring.fanIndex >= 0 ? "images/apps/" + ring.apps[ring.fanIndex].fileIcon : ""
                sourceSize: Qt.size(48, 48)
            }
            Text {
                anchors.top: parent.bottom
                anchors.topMargin: 5
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, 104)
                elide: Text.ElideMiddle
                text: small.modelData.name
                color: "white"
                font.pixelSize: 14
                style: Text.Outline
                styleColor: "#90101828"
            }
            MouseArea {
                anchors.fill: parent
                hoverEnabled: true
                onPositionChanged: mouse => {
                    if (ring.pointerMoved(this, mouse.x, mouse.y))
                        ring.fanCurrent = small.index
                }
                onClicked: ring.choose(small.index)
            }
        }
    }
}
