pragma ComponentBehavior: Bound

import QtQuick

// The app icons in a ring, and the bird in the lower left corner of the window
// with the name of what is highlighted around it. Exactly one icon is
// highlighted. An icon that is held can be moved.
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

    // The window's lower left corner, in these coordinates. The bird sits right
    // in it, in a circle that reaches past the window's edges and has the name
    // of what is highlighted inside it. The circle is centred as far from the
    // side as from the bottom, so that what is around it can mirror itself. The
    // drawing of the bird has empty space around it, so its own centre is
    // further in from the side and nearer the bottom.
    property point corner: Qt.point(0, height)
    readonly property point hubCentre: Qt.point(corner.x + 66, corner.y - 66)
    readonly property real hubRadius: 90
    readonly property point birdCentre: Qt.point(corner.x + 80, corner.y - 52)

    // Set when the highlight is on something else than the icons; what that
    // calls itself is then written around the bird.
    property string elsewhere

    // Where icons have been moved to, by name.
    readonly property var places: read(Prefs.iconPlaces)
    readonly property bool arranged: apps.some(app => places[app.name] !== undefined)
    // The icon that is being moved, or -1, and where it is now.
    property int moved: -1
    property point movedTo

    // The pointer is on an icon.
    signal touched()

    function read(text) {
        try {
            const found = JSON.parse(text)
            return found && typeof found === "object" ? found : {}
        } catch (error) {
            return {}
        }
    }

    // An app with recent documents, and On Deck, first show them in small icons
    // around itself. The other apps move aside along the ring to make room.
    property bool fanOpen: false
    property int fanIndex: -1
    property var fanItems: []
    // The highlighted small icon, or -1 when the highlight is on the ring.
    property int fanCurrent: -1
    // From 0, closed, to 1, open.
    property real spread: fanOpen ? 1 : 0
    Behavior on spread { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }
    // Wider when there are many of them.
    readonly property real fanRadius: fanItems.length > 5 ? 130 : 115
    // The free angle on each side of the app whose documents are shown.
    readonly property real fanGap: (fanItems.length > 5 ? 50 : 42) * Math.PI / 180

    signal activated(var app)
    signal recentRequested(int index)
    // One of the things on deck was chosen among the small icons.
    signal deckPicked(var item)

    // Where the mouse pointer was last seen. Qt also reports a movement when an
    // icon moves under a pointer at rest, which must not move the highlight.
    property point pointer: Qt.point(-1, -1)

    function pointerMoved(item, x, y) {
        const there = item.mapToItem(ring, x, y)
        const moved = Math.abs(there.x - pointer.x) > 1 || Math.abs(there.y - pointer.y) > 1
        pointer = there
        return moved
    }

    // The position of icon number i: where it has been put, or else in the ring,
    // clockwise from the top.
    function position(i) {
        if (i === moved)
            return movedTo
        const own = apps[i] ? places[apps[i].name] : undefined
        // A window of another shape must not leave an icon under the buttons.
        if (own)
            return allowed(Qt.point(own[0], own[1]))
        let angle = 2 * Math.PI * i / apps.length
        // The others make room along the ring, unless they have been arranged.
        if (!arranged && fanIndex >= 0 && i !== fanIndex) {
            const hub = 2 * Math.PI * fanIndex / apps.length
            const steps = wrap(i - fanIndex)
            const usual = 2 * Math.PI * steps / apps.length
            const aside = fanGap + (steps - 1) * (2 * Math.PI - 2 * fanGap) / (apps.length - 2)
            angle = hub + usual + spread * (aside - usual)
        }
        return Qt.point(centerX + radiusX * Math.sin(angle),
                        centerY - radiusY * Math.cos(angle))
    }

    // The position of small icon number i. The first one is up to the right. An
    // icon near the edge has them on the side towards the middle instead.
    function fanPosition(i) {
        const hub = position(fanIndex)
        const near = hub.x < 170 || hub.x > width - 170 || hub.y < 160 || hub.y > height - 170
        const inwards = Math.atan2(width / 2 - hub.x, hub.y - height / 2)
        const count = fanItems.length
        const angle = near
                ? inwards + (i - (count - 1) / 2) * Math.min(48, 240 / (count - 1)) * Math.PI / 180
                : (45 + i * 360 / Math.max(5, count)) * Math.PI / 180
        return Qt.point(hub.x + spread * fanRadius * Math.sin(angle),
                        hub.y - spread * fanRadius * Math.cos(angle))
    }

    // The first small icon is for a new document, or for all of On Deck.
    function openFan(index, entries) {
        const first = apps[index].view === "ondeck"
                ? { name: "All", all: true } : { name: "New", path: "" }
        fanItems = [first].concat(entries)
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
        const entry = fanItems[i]
        const app = entry.all ? apps[fanIndex]
                              : Object.assign({}, apps[fanIndex], { document: entry.path })
        closeFan()
        if (entry.item)
            deckPicked(entry.item)
        else
            activated(app)
    }

    function wrap(i) {
        return (i + apps.length) % apps.length
    }

    // One step along the ring: 1 clockwise, -1 counterclockwise.
    function step(direction) {
        currentIndex = wrap(currentIndex + direction)
    }

    // Takes up icon number i, to be moved.
    function lift(i) {
        closeFan()
        currentIndex = i
        movedTo = position(i)
        moved = i
    }

    // Keeps a place on the screen, clear of the corner with the bird, Settings
    // and the power button.
    function allowed(at) {
        let x = Math.max(50, Math.min(width - 50, at.x))
        let y = Math.max(50, Math.min(height - 50, at.y))
        const right = corner.x + 285
        const top = corner.y - 285
        if (x < right && y > top) {
            // Out the shorter way.
            if (right - x < y - top)
                x = right
            else
                y = top
        }
        return Qt.point(Math.round(x), Math.round(y))
    }

    // Puts down the icon that is being moved. One that it lands on takes its
    // old place.
    function drop() {
        const i = moved
        if (i < 0)
            return
        const at = allowed(movedTo)
        moved = -1
        const from = position(i)
        const next = Object.assign({}, places)
        for (let other = 0; other < apps.length; ++other) {
            const there = position(other)
            if (other !== i && Math.hypot(there.x - at.x, there.y - at.y) < 70) {
                next[apps[other].name] = [from.x, from.y]
                break
            }
        }
        next[apps[i].name] = [at.x, at.y]
        Prefs.iconPlaces = JSON.stringify(next)
    }

    // Arrow key while an icon is held with the keyboard.
    function push(dx, dy) {
        movedTo = allowed(Qt.point(movedTo.x + dx * 40, movedTo.y + dy * 40))
    }

    // Arrow key: go to the neighbor that lies furthest in the arrow's direction.
    // If neither neighbor lies that way, nothing happens. With icons moved
    // about, it is the nearest one in that direction.
    function move(dx, dy) {
        const here = position(currentIndex)
        if (arranged) {
            let nearest = currentIndex
            let distance = Infinity
            for (let i = 0; i < apps.length; ++i) {
                const there = position(i)
                const along = (there.x - here.x) * dx + (there.y - here.y) * dy
                const across = Math.abs((there.x - here.x) * dy)
                             + Math.abs((there.y - here.y) * dx)
                if (i !== currentIndex && along > 1 && along + 2 * across < distance) {
                    nearest = i
                    distance = along + 2 * across
                }
            }
            currentIndex = nearest
            return
        }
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
        if (apps[currentIndex].recent || (apps[currentIndex].view === "ondeck" && onDeck > 0))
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

    Glass {
        objectName: "frost"
        picture: ring.backdrop
        center: ring.hubCentre
        radius: ring.hubRadius
    }

    Image {
        objectName: "logo"
        x: ring.birdCentre.x - width / 2
        y: ring.birdCentre.y - height / 2
        source: "images/logo.svg"
        sourceSize: Qt.size(154, 154)
    }

    ArcText {
        objectName: "appName"
        center: ring.hubCentre
        radius: 78
        pixelSize: 15
        text: ring.elsewhere !== "" ? ring.elsewhere
              : ring.fanCurrent >= 0
              ? (ring.fanItems[ring.fanCurrent].path === "" ? ring.apps[ring.fanIndex].newLabel
                 : ring.fanItems[ring.fanCurrent].all ? "All of On Deck"
                 : ring.fanItems[ring.fanCurrent].name)
              : ring.apps.length ? ring.apps[ring.currentIndex].name : ""
    }

    ArcText {
        objectName: "dateLabel"
        center: ring.hubCentre
        radius: 63
        pixelSize: 11
        visible: ring.onClock && ring.elsewhere === "" && ring.fanCurrent < 0
        text: ring.now.toLocaleDateString(Qt.locale("en_GB"), "dddd d MMMM")
    }

    Timer {
        interval: 2000
        running: ring.visible
        repeat: true
        onTriggered: ring.now = new Date()
    }

    Repeater {
        model: ring.apps

        delegate: Rectangle {
            id: bubble

            required property int index
            required property var modelData

            readonly property bool selected: index === ring.currentIndex && ring.fanCurrent < 0
                                             && ring.elsewhere === ""
            readonly property bool lifted: index === ring.moved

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
            scale: lifted ? 1.35 : selected ? 1.18 : 1
            z: lifted ? 1 : 0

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
                // From the middle of the icon to where it was taken hold of.
                property point grip

                anchors.fill: parent
                hoverEnabled: true
                pressAndHoldInterval: 500
                // Only when the mouse moves, so that a mouse at rest does not
                // take the highlight away from the keyboard.
                onPositionChanged: mouse => {
                    if (bubble.lifted && pressed) {
                        const at = mapToItem(ring, mouse.x, mouse.y)
                        ring.movedTo = Qt.point(at.x + grip.x, at.y + grip.y)
                        return
                    }
                    if (ring.moved >= 0 || !ring.pointerMoved(this, mouse.x, mouse.y))
                        return
                    ring.currentIndex = bubble.index
                    ring.fanCurrent = -1
                    ring.touched()
                }
                onPressAndHold: mouse => {
                    const at = mapToItem(ring, mouse.x, mouse.y)
                    grip = Qt.point(bubble.place.x - at.x, bubble.place.y - at.y)
                    ring.touched()
                    ring.lift(bubble.index)
                }
                onReleased: {
                    if (bubble.lifted)
                        ring.drop()
                }
                onCanceled: {
                    if (bubble.lifted)
                        ring.moved = -1
                }
                onClicked: mouse => {
                    ring.pointerMoved(this, mouse.x, mouse.y)
                    ring.currentIndex = bubble.index
                    ring.fanCurrent = -1
                    ring.touched()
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
            readonly property bool isAll: modelData.all === true
            readonly property point place: ring.fanIndex >= 0 ? ring.fanPosition(index)
                                                             : Qt.point(0, 0)

            objectName: isNew ? "fan-new" : isAll ? "fan-all" : "fan-" + (index - 1)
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
                source: small.modelData.icon ? small.modelData.icon
                        : small.isAll ? "images/apps/ondeck.svg"
                        : ring.fanIndex >= 0 && ring.apps[ring.fanIndex].fileIcon
                          ? "images/apps/" + ring.apps[ring.fanIndex].fileIcon : ""
                sourceSize: Qt.size(48, 48)
            }
            Text {
                anchors.top: parent.bottom
                anchors.topMargin: 5
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, 104)
                // The end of a file name tells what it is.
                elide: small.modelData.item && small.modelData.item.kind !== "file"
                       ? Text.ElideRight : Text.ElideMiddle
                text: small.modelData.name
                textFormat: Text.PlainText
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
