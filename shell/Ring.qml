pragma ComponentBehavior: Bound

import QtQuick
import "dates.js" as Dates

// The app icons in a ring, and a Winter Night half circle in the middle of the lower
// edge with the name of what is highlighted in it, above the albatross mark. Exactly one icon is
// highlighted. An icon that is held can be moved.
Item {
    id: ring

    property var apps: []
    // Unread chat messages, shown on the Squid icon.
    property int unread: 0
    // Things left to do, shown on the On Deck icon.
    property int onDeck: 0
    // The names of the apps that are open, and of those that are playing sound.
    property var openApps: []
    property var playingApps: []
    // The names of the apps and stores that have been added and not opened yet,
    // which send out the word "new".
    property var newApps: []
    // Set while the home screen is what is seen: nothing moves otherwise.
    property bool awake: true
    property int currentIndex: 0
    // Shown in the Tick Tock icon, and as a date when it is highlighted.
    property date now: new Date()
    readonly property bool onClock: apps[currentIndex]?.icon === "clock"

    // The picture behind the home screen.
    property Image backdrop: null
    readonly property real centerX: width / 2
    // Above the middle, and flatter than it is wide: below it are the half circle
    // and the buttons around it.
    readonly property real centerY: height / 2 - 72
    readonly property real radiusX: 330
    readonly property real radiusY: 183

    // The window's lower edge, in these coordinates, which the half circle stands on.
    property real floorY: height
    readonly property point hubCentre: Qt.point(centerX, floorY)
    readonly property real hubRadius: 108

    // Set when the highlight is on something else than the icons; what that
    // calls itself is then written in the half circle.
    property string elsewhere

    // Where icons have been moved to, by name.
    readonly property var places: read(Prefs.iconPlaces)
    // In two rows instead of the circle (Settings, Appearance). The arrows then go
    // to the nearest icon, as when icons have been moved.
    readonly property bool rows: Prefs.iconLayout === "rows"
    readonly property bool arranged: rows || apps.some(app => places[app.name] !== undefined)
    // The icon that is being moved, or -1, and where it is now.
    property int moved: -1
    property point movedTo

    // How long an icon is held before it comes loose, with the mouse or a finger.
    // The icon shrinks a little at once, and then jumps up when it is loose.
    readonly property int holdTime: 250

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

    // An app with recent documents first shows them in small icons around itself. The other apps move aside along the ring to make room.
    property bool fanOpen: false
    property int fanIndex: -1
    property var fanItems: []
    // The highlighted small icon, or -1 when the highlight is on the ring.
    property int fanCurrent: -1
    // From 0, closed, to 1, open.
    property real spread: fanOpen ? 1 : 0
    Behavior on spread { NumberAnimation { duration: Theme.ms(220); easing.type: Easing.OutCubic } }
    // Wider when there are many of them.
    readonly property real fanRadius: fanItems.length > 7 ? 150 : fanItems.length > 5 ? 130 : 115
    // How far from the middle of a small icon the middle of another icon is kept:
    // the sizes of the two and a good margin, and more below, where the name is.
    readonly property real fanClear: 104
    readonly property real fanClearBelow: 130
    // The free angle on each side of the app whose documents are shown.
    readonly property real fanGap: (fanItems.length > 5 ? 50 : 42) * Math.PI / 180

    // A group counts as open, or playing, when one of its apps is.
    function among(names, app) {
        return app.members ? app.members.some(member => names.includes(member.name))
                           : names.includes(app.name)
    }

    // New: itself, or one of its small icons, as a store under Apps.
    function isNew(app) {
        return newApps.length > 0 && (newApps.includes(app.name)
                || (app.members ?? app.stores ?? []).some(member => newApps.includes(member.name)))
    }

    // How far the rings around open apps have turned, in degrees, and how far
    // the notes have come, from 0 to 1. Twenty steps a second, and none at all
    // when there is nothing to show: an old computer has better things to do. With
    // Reduce motion on they stand still.
    property real turn: 0
    property real beat: 0
    // How far the words "new" have come: three words every three seconds.
    property real newBeats: 0

    Timer {
        interval: 50
        running: ring.awake && ring.visible && !Theme.still && ring.apps.some(
                     app => ring.among(ring.openApps, app) || ring.among(ring.playingApps, app)
                            || ring.isNew(app))
        repeat: true
        onTriggered: {
            // Once round in twenty seconds, and a note is on its way for two.
            ring.turn = (ring.turn + 0.9) % 360
            ring.beat = (ring.beat + 0.025) % 1
            ring.newBeats = (ring.newBeats + 1 / 60) % 1200
        }
    }

    // An icon can come and go, as Apps does.
    onAppsChanged: {
        closeFan()
        moved = -1
        currentIndex = Math.max(0, Math.min(currentIndex, apps.length - 1))
    }

    signal activated(var app)
    signal recentRequested(int index)
    // One of the things on deck was chosen among the small icons.

    // An icon was put on another. The one put down is not moved.
    signal mergeRequested(var dragged, var target)
    // The small icons of a group asked to change it.
    signal groupEditRequested(var group)

    // Where the mouse pointer was last seen. Qt also reports a movement when an
    // icon moves under a pointer at rest, which must not move the highlight.
    property point pointer: Qt.point(-1, -1)

    function pointerMoved(item, x, y) {
        const there = item.mapToItem(ring, x, y)
        const moved = Math.abs(there.x - pointer.x) > 1 || Math.abs(there.y - pointer.y) > 1
        pointer = there
        return moved
    }

    // The position of icon number i. The ones that are not where the small icons
    // open are as they are; those that would lie near them move aside, and come
    // back when the small ones close.
    function position(i) {
        if (i === moved)
            return movedTo
        return i < spreadPlaces.length ? spreadPlaces[i] : restingPosition(i)
    }

    // Where all the icons are while small icons are open, worked out once for all of
    // them. Those near a small icon move straight away from it, and push the icons
    // they come too close to, which push the next: a chain, so that no icon is left
    // on another. Two icons are kept as far apart as the small icons keep them, or as
    // far as they are at rest if that is less. The one that opened and one being
    // moved stay put.
    readonly property var spreadPlaces: fanIndex >= 0 && spread > 0 ? clearedPlaces() : []

    function clearedPlaces() {
        const count = apps.length
        const rest = []
        const at = []
        const pushed = []
        for (let i = 0; i < count; ++i) {
            rest.push(i === moved ? movedTo : restingPosition(i))
            const fixed = i === fanIndex || i === moved
            at.push(fixed ? rest[i] : clearOfFan(rest[i]))
            pushed.push(at[i].x !== rest[i].x || at[i].y !== rest[i].y)
        }
        // How near two places are, as a share of the room an icon needs: wide enough
        // beside it, and taller, for the name under it.
        const nearness = (a, b) => Math.hypot((b.x - a.x) / fanClear, (b.y - a.y) / fanClearBelow)
        // A few passes over every pair are enough for a home screen.
        for (let pass = 0; pass < 8; ++pass) {
            let changed = false
            for (let a = 0; a < count; ++a) {
                for (let b = a + 1; b < count; ++b) {
                    if (!pushed[a] && !pushed[b])
                        continue
                    const need = Math.min(1, nearness(rest[a], rest[b]))
                    const now = nearness(at[a], at[b])
                    if (now >= need - 0.01)
                        continue
                    const stillA = a === fanIndex || a === moved
                    const stillB = b === fanIndex || b === moved
                    if (stillA && stillB)
                        continue
                    // The one that was pushed pushes the other; two that were both
                    // pushed make room half each.
                    let shareA = stillA ? 0 : stillB ? 1 : !pushed[a] ? 1 : !pushed[b] ? 0 : 0.5
                    let dx = at[b].x - at[a].x
                    let dy = at[b].y - at[a].y
                    if (Math.hypot(dx, dy) < 1) {
                        dx = rest[b].x - rest[a].x
                        dy = rest[b].y - rest[a].y
                        if (Math.hypot(dx, dy) < 1)
                            dy = 1
                    }
                    const grow = need / Math.max(0.001, nearness(Qt.point(0, 0), Qt.point(dx, dy))) - 1
                    const moveA = Qt.point(at[a].x - dx * grow * shareA, at[a].y - dy * grow * shareA)
                    const moveB = Qt.point(at[b].x + dx * grow * (1 - shareA),
                                           at[b].y + dy * grow * (1 - shareA))
                    if (shareA > 0) {
                        at[a] = clearOfFan(allowed(moveA))
                        pushed[a] = true
                    }
                    if (shareA < 1) {
                        at[b] = clearOfFan(allowed(moveB))
                        pushed[b] = true
                    }
                    changed = true
                }
            }
            if (!changed)
                break
        }
        return at
    }

    // Keeps a place at a good distance from every small icon, and from the name
    // under it. The way out is straight away from the small icon.
    function clearOfFan(at) {
        let x = at.x
        let y = at.y
        let pushed = false
        for (let pass = 0; pass < 2; ++pass) {
            for (let k = 0; k < fanItems.length; ++k) {
                const small = fanPosition(k)
                const dx = x - small.x
                const dy = y - small.y
                // Below a small icon its name is written.
                const least = dy > 0 ? fanClearBelow : fanClear
                const distance = Math.hypot(dx, dy)
                if (distance >= least)
                    continue
                pushed = true
                if (distance < 1) {
                    y = small.y - least
                } else {
                    x = small.x + dx / distance * least
                    y = small.y + dy / distance * least
                }
            }
        }
        return pushed ? allowed(Qt.point(x, y)) : at
    }

    // Where icon number i is when it has not been moved aside, clockwise from the top.
    function restingPosition(i) {
        const own = apps[i] ? places[apps[i].name] : undefined
        // Nor may an icon that was put somewhere else come to lie under them.
        if (own)
            return allowed(Qt.point(own[0], own[1]))
        if (rows)
            return rowPosition(i)
        const first = Math.PI / apps.length
        let angle = first + 2 * Math.PI * i / apps.length
        // The others make room along the ring, unless they have been arranged.
        if (!arranged && fanIndex >= 0 && i !== fanIndex && spread > 0) {
            const hub = first + 2 * Math.PI * fanIndex / apps.length
            const steps = wrap(i - fanIndex)
            const usual = 2 * Math.PI * steps / apps.length
            const aside = fanGap + (steps - 1) * (2 * Math.PI - 2 * fanGap) / (apps.length - 2)
            angle = hub + usual + spread * (aside - usual)
        }
        return Qt.point(centerX + radiusX * Math.sin(angle),
                        centerY - radiusY * Math.cos(angle))
    }

    // Two rows across the middle, the first one the longer, each centred.
    function rowPosition(i) {
        const first = Math.ceil(apps.length / 2)
        const second = i >= first
        const count = second ? apps.length - first : first
        const column = second ? i - first : i
        const gap = Math.min(118, (width - 160) / Math.max(1, first))
        return Qt.point(centerX + (column - (count - 1) / 2) * gap,
                        centerY + (second ? 64 : -64))
    }

    // The position of small icon number i. The first one is up to the right. An
    // icon near the edge has them on the side towards the middle instead.
    function fanPosition(i) {
        // Where the icon that opened rests, which does not move aside.
        const hub = fanIndex === moved ? movedTo : restingPosition(fanIndex)
        // Also an icon above the half circle: its small ones open upwards.
        const near = hub.x < 170 || hub.x > width - 170 || hub.y < 160 || hub.y > height - 170
                     || (hub.y > floorY - 320 && Math.abs(hub.x - width / 2) < 260)
        const inwards = Math.atan2(width / 2 - hub.x, hub.y - height / 2)
        const count = fanItems.length
        const angle = near
                ? inwards + (i - (count - 1) / 2) * Math.min(48, 240 / (count - 1)) * Math.PI / 180
                : (45 + i * 360 / Math.max(5, count)) * Math.PI / 180
        return Qt.point(hub.x + spread * fanRadius * Math.sin(angle),
                        hub.y - spread * fanRadius * Math.cos(angle))
    }

    // What a small icon shows for an app: its picture, or its colour and symbol.
    function memberEntry(app) {
        return { name: app.name, app: app, glyph: app.glyph, tint: app.tint,
                 icon: app.picture ? app.picture
                       : app.icon === "clock" ? "images/apps/clock.svg"
                       : "images/apps/" + app.icon }
    }

    // The apps of a group, in small icons, and last one to change the group.
    function openGroup(index) {
        fanItems = apps[index].members.map(memberEntry).concat([{ name: "Edit", edit: true }])
        fanIndex = index
        fanCurrent = 0
        fanOpen = true
    }

    // Apps: the stores that are on, Steam and Cloud games, in small icons.
    function openStores(index) {
        fanItems = apps[index].stores.map(memberEntry)
        fanIndex = index
        fanCurrent = 0
        fanOpen = true
    }

    // The first small icon is for a new document.
    function openFan(index, entries) {
        fanItems = [{ name: "New", path: "" }].concat(entries)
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
        if (entry.edit) {
            const group = apps[fanIndex]
            closeFan()
            groupEditRequested(group)
            return
        }
        if (entry.app) {
            closeFan()
            activated(entry.app)
            return
        }
        const app = Object.assign({}, apps[fanIndex], { document: entry.path })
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

    // Takes up icon number i, to be moved.
    function lift(i) {
        // One that is not there yet stays where it is.
        if (apps[i].pending)
            return
        closeFan()
        currentIndex = i
        movedTo = position(i)
        moved = i
    }

    // Keeps a place on the screen, clear of the search box at the top, and of
    // the half circle at the bottom with the buttons around it.
    function allowed(at) {
        let x = Math.max(50, Math.min(width - 50, at.x))
        let y = Math.max(50, Math.min(height - 50, at.y))
        if (Math.abs(x - width / 2) < 160)
            y = Math.max(105, y)
        const reach = 210
        const beside = x - hubCentre.x
        const top = floorY - 235
        if (Math.abs(beside) < reach && y > top) {
            // Out the shorter way.
            if (reach - Math.abs(beside) < y - top)
                x = hubCentre.x + (beside < 0 ? -reach : reach)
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
            if (other !== i && !apps[other].pending && Math.hypot(there.x - at.x, there.y - at.y) < 70) {
                // An app on another makes a group, or joins one. The icon goes
                // back to where it was until that is decided.
                if (!apps[i].members) {
                    mergeRequested(apps[i], apps[other])
                    return
                }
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
        if (apps[currentIndex].stores)
            openStores(currentIndex)
        else if (apps[currentIndex].members)
            openGroup(currentIndex)
        else if (apps[currentIndex].recent)
            recentRequested(currentIndex)
        else
            activated(apps[currentIndex])
    }

    // The thick ring around an app that is open, which turns slowly clockwise.
    component OpenRing: Image {
        property int size: 83

        anchors.centerIn: parent
        width: size
        height: size
        source: visible ? "images/open-ring.svg" : ""
        sourceSize: Qt.size(size * Pixels.stage, size * Pixels.stage)
        rotation: ring.turn
    }

    // A click beside the icons closes the small ones.
    MouseArea {
        anchors.fill: parent
        enabled: ring.fanOpen
        onClicked: ring.closeFan()
    }

    // Only its upper half is on the screen.
    Rectangle {
        objectName: "hub"
        x: ring.hubCentre.x - ring.hubRadius
        y: ring.hubCentre.y - ring.hubRadius
        width: 2 * ring.hubRadius
        height: width
        radius: ring.hubRadius
        color: Theme.night
    }

    // The mark in the middle of what is seen of it, clear of the name and the date
    // written along its edge.
    Image {
        objectName: "logo"
        x: ring.hubCentre.x - width / 2
        y: ring.hubCentre.y - height - 4
        width: 54
        height: 54
        source: "images/bird.svg"
        sourceSize: Qt.size(width * Pixels.stage, height * Pixels.stage)
        fillMode: Image.PreserveAspectFit
        smooth: true
    }

    ArcText {
        objectName: "appName"
        center: ring.hubCentre
        radius: 90
        pixelSize: 15
        color: Theme.onDark
        text: ring.elsewhere !== "" ? ring.elsewhere
              : ring.fanCurrent >= 0
              ? (ring.fanItems[ring.fanCurrent].path === "" ? ring.apps[ring.fanIndex].newLabel
                 : ring.fanItems[ring.fanCurrent].name)
              : Jobs.label(ring.apps[ring.currentIndex]) || (ring.apps[ring.currentIndex]?.name ?? "")
    }

    ArcText {
        objectName: "dateLabel"
        center: ring.hubCentre
        radius: 72
        pixelSize: 12
        color: Theme.onDark
        visible: ring.onClock && ring.elsewhere === "" && ring.fanCurrent < 0
        // The day, and the date as it is chosen to be written; in words without the year.
        text: ring.now.toLocaleDateString(Qt.locale("en_GB"), "dddd") + " "
              + (Prefs.dateFormat === "long" ? Dates.short(ring.now, "long")
                                             : Dates.format(ring.now, Prefs.dateFormat))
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
            width: 67
            height: width
            radius: width / 2
            // An icon with a colour of its own: a group, or an app that was given one.
            readonly property bool tinted: modelData.glyph !== undefined
            color: tinted ? modelData.tint : selected ? Theme.panel : Theme.glass("#d9e6f1eb")
            border.color: selected ? Theme.focus : Theme.edge
            border.width: selected ? 4 : 1
            scale: lifted ? 1.35 : holding.pressed ? 0.94 : selected ? 1.18 : 1
            z: lifted ? 1 : 0

            Behavior on scale { NumberAnimation { duration: Theme.ms(90) } }

            readonly property bool isClock: modelData.icon === "clock"
            readonly property bool open: ring.among(ring.openApps, modelData)
            readonly property bool playing: ring.among(ring.playingApps, modelData)
            // Being added, removed or started: {kind, percent}, or null.
            readonly property var job: Jobs.doingWith(modelData)

            OpenRing {
                objectName: "open-" + bubble.modelData.name
                visible: bubble.open
                size: 83
            }

            // Small notes that leave the icon one after another, to each side and
            // upwards.
            Repeater {
                model: bubble.playing ? 3 : 0

                delegate: Image {
                    id: note

                    required property int index
                    readonly property real along: (ring.beat + index / 3) % 1
                    readonly property real angle: [-55, 60, 5][index] * Math.PI / 180
                    readonly property real far: 35 + 32 * along

                    objectName: "note-" + bubble.modelData.name + "-" + index
                    x: bubble.width / 2 + far * Math.sin(angle) - width / 2
                    y: bubble.height / 2 - far * Math.cos(angle) - height / 2
                    width: 18
                    height: 18
                    // There at once, and fading towards the end.
                    opacity: Math.min(1, along * 8, (1 - along) * 2.5)
                    source: "images/note.svg"
                    sourceSize: Qt.size(width * Pixels.stage, height * Pixels.stage)
                }
            }

            // Added and not opened yet.
            Loader {
                anchors.fill: parent
                active: ring.isNew(bubble.modelData)

                sourceComponent: NewWords {
                    name: bubble.modelData.name
                    beats: ring.newBeats
                }
            }

            Image {
                anchors.centerIn: parent
                visible: !bubble.isClock && !bubble.tinted
                // An app from Flathub brings its own picture, if it has one.
                source: bubble.isClock || bubble.tinted ? ""
                        : bubble.modelData.picture ? bubble.modelData.picture
                        : "images/apps/" + bubble.modelData.icon
                // Fills the circle, leaving a grey rim.
                readonly property int size: bubble.modelData.size ?? 56
                sourceSize: Qt.size(size * Pixels.stage, size * Pixels.stage)
                width: size
                height: size
                fillMode: Image.PreserveAspectFit
                // Faint until the app is there.
                opacity: bubble.modelData.pending ? 0.4 : 1
            }

            Image {
                anchors.centerIn: parent
                visible: bubble.tinted
                source: bubble.tinted ? "images/glyphs/" + bubble.modelData.glyph + ".svg" : ""
                sourceSize: Qt.size(37 * Pixels.stage, 37 * Pixels.stage)
                width: 37
                height: 37
                fillMode: Image.PreserveAspectFit
            }
            Loader {
                anchors.centerIn: parent
                width: 86
                height: 86
                // A queued app is only faint, as one not there yet.
                active: bubble.job !== null && bubble.job.kind !== "queued"

                sourceComponent: ProgressCircle {
                    objectName: "progress-" + bubble.modelData.name
                    percent: bubble.job?.percent ?? -1
                    failed: bubble.job?.kind === "failed"
                    moving: ring.awake && ring.visible
                }
            }

            // How many apps a group holds.
            Rectangle {
                objectName: bubble.modelData.members ? "groupCount" : ""
                visible: bubble.modelData.members !== undefined
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.rightMargin: -2
                anchors.bottomMargin: -2
                width: 22
                height: 22
                radius: 11
                color: Theme.panel
                border.color: Theme.edge
                border.width: 1

                Text {
                    anchors.centerIn: parent
                    text: bubble.modelData.members ? bubble.modelData.members.length : ""
                    color: Theme.text
                    font.pixelSize: 12
                    font.bold: true
                }
            }

            // The Tick Tock icon shows the time itself.
            Rectangle {
                anchors.centerIn: parent
                visible: bubble.isClock
                width: 56
                height: width
                radius: width / 2
                color: Theme.forest

                Column {
                    anchors.centerIn: parent

                    Text {
                        objectName: bubble.isClock ? "timeLabel" : ""
                        anchors.horizontalCenter: parent.horizontalCenter
                        // "AP" makes Qt count twelve hours; only the digits are kept here.
                        text: Prefs.clock24 ? Qt.formatTime(ring.now, "HH:mm")
                                            : Qt.formatTime(ring.now, "h:mm AP").split(" ")[0]
                        color: "white"
                        font.pixelSize: 15
                        font.bold: true
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        visible: !Prefs.clock24
                        text: ring.now.getHours() < 12 ? "AM" : "PM"
                        color: "white"
                        font.pixelSize: 10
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
                width: Math.max(24, count.implicitWidth + 12)
                height: 24
                radius: 12
                color: Theme.accent
                border.color: "white"
                border.width: 2

                Text {
                    id: count

                    objectName: parent.isChat ? "unreadCount" : parent.isDeck ? "deckCount" : ""
                    anchors.centerIn: parent
                    text: parent.number > 99 ? "99+" : parent.number
                    color: "white"
                    font.pixelSize: 14
                    font.bold: true
                }
            }

            MouseArea {
                id: holding

                // From the middle of the icon to where it was taken hold of.
                property point grip

                anchors.fill: parent
                hoverEnabled: true
                pressAndHoldInterval: ring.holdTime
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
            readonly property point place: ring.fanIndex >= 0 ? ring.fanPosition(index)
                                                             : Qt.point(0, 0)

            readonly property bool isEdit: modelData.edit === true
            readonly property bool tinted: modelData.glyph !== undefined

            objectName: modelData.app ? "member-" + modelData.name
                        : isEdit ? "fan-edit" : isNew ? "fan-new"
                        : "fan-" + (index - 1)
            x: place.x - width / 2
            y: place.y - height / 2
            width: 60
            height: width
            radius: width / 2
            visible: ring.spread > 0
            enabled: ring.fanOpen
            opacity: ring.spread
            color: tinted ? modelData.tint : selected ? Theme.panel : Theme.glass("#e6e6f1eb")
            border.color: selected ? Theme.focus : Theme.edge
            border.width: selected ? 4 : 1
            scale: selected ? 1.18 : 1

            Behavior on scale { NumberAnimation { duration: Theme.ms(90) } }

            // Also on an open app of a group.
            OpenRing {
                visible: small.modelData.app !== undefined
                         && ring.among(ring.openApps, small.modelData.app)
                size: 76
            }
            // And on one that is new.
            Loader {
                anchors.fill: parent
                active: small.modelData.app !== undefined && ring.isNew(small.modelData.app)

                sourceComponent: NewWords {
                    name: small.modelData.name
                    beats: ring.newBeats
                    start: 34
                    travel: 28
                    pixelSize: 13
                }
            }
            // And the circle of one being started, as Steam under Apps, which
            // takes a while.
            Loader {
                id: smallJob

                readonly property var job: small.modelData.app !== undefined
                                           ? Jobs.doingWith(small.modelData.app) : null

                anchors.centerIn: parent
                width: 76
                height: 76
                active: job !== null && job.kind !== "queued"

                sourceComponent: ProgressCircle {
                    objectName: "progress-" + small.modelData.name
                    percent: smallJob.job?.percent ?? -1
                    failed: smallJob.job?.kind === "failed"
                    moving: ring.awake && ring.visible
                }
            }

            Text {
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -2
                visible: small.isNew
                text: "+"
                color: Theme.label
                font.pixelSize: 36
            }
            Text {
                anchors.centerIn: parent
                visible: small.isEdit
                text: "✎"
                color: Theme.label
                font.pixelSize: 28
            }
            Image {
                anchors.centerIn: parent
                visible: small.tinted
                source: small.tinted ? "images/glyphs/" + small.modelData.glyph + ".svg" : ""
                sourceSize: Qt.size(34 * Pixels.stage, 34 * Pixels.stage)
                width: 34
                height: 34
                fillMode: Image.PreserveAspectFit
            }
            Image {
                anchors.centerIn: parent
                visible: !small.isNew && !small.isEdit && !small.tinted
                source: small.modelData.icon ? small.modelData.icon
                        : ring.fanIndex >= 0 && ring.apps[ring.fanIndex].fileIcon
                          ? "images/apps/" + ring.apps[ring.fanIndex].fileIcon : ""
                sourceSize: Qt.size(48 * Pixels.stage, 48 * Pixels.stage)
                width: 48
                height: width
                fillMode: Image.PreserveAspectFit
            }
            Text {
                anchors.top: parent.bottom
                anchors.topMargin: 5
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, 104)
                // The end of a file name tells what it is.
                elide: Text.ElideMiddle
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
