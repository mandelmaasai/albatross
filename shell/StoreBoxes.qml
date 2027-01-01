pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The app stores in Settings, Apps, as large boxes, two and two: Flathub,
// Debian packages, Steam, Cloud games and Google Play, each with its name, what
// it is and whether it is set up. Pressing one opens a window about it
// (StoreSheet.qml), where it is set up or turned off. Steam and Google Play on a
// computer they are not made for are greyed and cannot be pressed. Each box has a picture of its own behind it
// (images/stores), under a light see-through layer so that the words stand out. Left and Right go along a row, Up and Down
// between the rows and out of the boxes.
Grid {
    id: grid

    // Where Up and Down lead out of the boxes, and the page they lie in.
    property Item page: null

    // A box was pressed: "flathub", "debian", "steam", "xcloud" or "android".
    signal chosen(string store)

    readonly property string steamId: "com.valvesoftware.Steam"
    readonly property bool steamInstalled: Flathub.installed.some(app => app.id === steamId)
    readonly property bool steamBusy: Flathub.working === steamId
    readonly property bool steamQueued: Flathub.queued.some(app => app.id === steamId)

    // What does not change, so that the boxes are not made anew (and the
    // highlight lost) when one is set up.
    readonly property var stores: [
        { key: "flathub", name: "Flathub", picture: "images/settings/flathub.svg",
          backdrop: "images/stores/flathub.svg",
          about: "Free apps from other makers" },
        { key: "debian", name: "Debian packages", picture: "images/settings/debian.svg",
          backdrop: "images/stores/debian.svg",
          about: "Apps from Debian, the base of Albatross" },
        { key: "steam", name: "Steam", picture: "images/glyphs/game.svg", tint: Theme.night,
          backdrop: "images/stores/steam.jpg",
          about: "A shop for games" },
        { key: "xcloud", name: "Cloud games", picture: "images/apps/cloud-gaming.svg",
          backdrop: "images/stores/xcloud.jpg",
          about: "Xbox games over the internet" },
        { key: "android", name: "Google Play", picture: "images/settings/google-play.svg",
          backdrop: "images/stores/google-play.svg",
          about: "Android apps and games" }
    ]

    // Steam or Google Play cannot be used on this computer.
    function isOff(key) {
        return (key === "steam" && !Flathub.steamRuns) || (key === "android" && !Android.runs)
    }

    // What is said when it is not set up.
    function offWord(key) {
        if (key === "steam" || (key === "android" && !Android.ready))
            return "Not installed"
        return "Off"
    }

    // Whether it is set up, or what is being done with it; "" if it is not set up.
    function stateOf(key) {
        if (key === "flathub")
            return Prefs.flathub ? "On" : ""
        if (key === "debian")
            return Prefs.debian ? "On" : ""
        if (key === "xcloud")
            return Prefs.xcloud ? "On" : ""
        if (key === "android") {
            if (!Android.runs)
                return "Not on this computer"
            if (Android.working === "remove")
                return "Removing…"
            if (Android.working === "install")
                return Android.begun ? "Downloading…" + (Android.percent >= 0 ? " " + Android.percent + "%" : "")
                                     : "Installing…"
            return Android.ready && Prefs.android ? "On" : ""
        }
        if (!Flathub.steamRuns)
            return "Not on this computer"
        if (steamBusy)
            return steamInstalled ? "Removing…"
                   : "Downloading…" + (Flathub.percent >= 0 ? " " + Flathub.percent + "%" : "")
        if (steamQueued)
            return "Queued"
        return steamInstalled ? "Installed" : ""
    }

    function focusStore(key) {
        const at = stores.findIndex(entry => entry.key === key)
        boxes.itemAt(Math.max(0, at)).forceActiveFocus()
    }

    // Out of the boxes, to the choice before or after them on the page.
    function leave(forward) {
        const from = boxes.itemAt(forward ? boxes.count - 1 : 0)
        const next = from.nextItemInFocusChain(forward)
        for (let item = next; item; item = item.parent) {
            if (item === grid.page) {
                next.forceActiveFocus()
                return
            }
        }
    }

    columns: 2
    spacing: 12

    Repeater {
        id: boxes

        model: grid.stores

        delegate: Rectangle {
            id: box

            required property var modelData
            required property int index
            readonly property bool off: grid.isOff(modelData.key)
            readonly property string state: grid.stateOf(modelData.key)
            readonly property bool on: state !== "" && !off

            function go(step) {
                const next = boxes.itemAt(index + step)
                if (next)
                    next.forceActiveFocus()
                else
                    grid.leave(step > 0)
            }

            function choose() {
                if (!off)
                    grid.chosen(modelData.key)
            }

            objectName: "store-" + modelData.key
            width: (grid.width - grid.spacing) / 2
            height: 132
            radius: 14
            color: "transparent"
            activeFocusOnTab: true

            Keys.onLeftPressed: event => {
                if (index % 2 === 1)
                    go(-1)
                else
                    event.accepted = false
            }
            Keys.onRightPressed: if (index % 2 === 0) go(1)
            Keys.onUpPressed: go(index >= 2 ? -2 : -boxes.count)
            Keys.onDownPressed: go(index + 2 < boxes.count ? 2 : boxes.count)
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                        || event.key === Qt.Key_Space) {
                    if (!event.isAutoRepeat)
                        box.choose()
                    event.accepted = true
                }
            }

            // The picture, and over it a light layer, half see-through.
            Item {
                anchors.fill: parent
                opacity: box.off ? 0.35 : 1

                Image {
                    anchors.fill: parent
                    source: box.modelData.backdrop
                    sourceSize.width: Math.round(box.width * Pixels.stage)
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                }
                // Strongest where the words are, on the left, so that they stand out,
                // and lightest on the right, where the picture is seen.
                Rectangle {
                    id: veil

                    readonly property color shade: box.off ? Theme.page
                                                   : area.containsMouse ? Theme.hover : Theme.panel

                    anchors.fill: parent
                    gradient: Gradient {
                        orientation: Gradient.Horizontal

                        GradientStop { position: 0; color: Qt.alpha(veil.shade, 0.88) }
                        GradientStop { position: 0.6; color: Qt.alpha(veil.shade, 0.7) }
                        GradientStop { position: 1; color: Qt.alpha(veil.shade, 0.4) }
                    }
                }
            }
            // The corners outside the rounding, in the colour of the block.
            Shape {
                anchors.fill: parent

                ShapePath {
                    id: corner

                    readonly property real w: box.width
                    readonly property real h: box.height
                    readonly property real r: box.radius

                    fillColor: Theme.panel
                    fillRule: ShapePath.OddEvenFill
                    strokeColor: "transparent"

                    PathSvg {
                        path: "M0 0H" + corner.w + "V" + corner.h + "H0Z"
                              + "M" + corner.r + " 0H" + (corner.w - corner.r)
                              + "A" + corner.r + " " + corner.r + " 0 0 1 " + corner.w + " " + corner.r
                              + "V" + (corner.h - corner.r)
                              + "A" + corner.r + " " + corner.r + " 0 0 1 " + (corner.w - corner.r) + " " + corner.h
                              + "H" + corner.r
                              + "A" + corner.r + " " + corner.r + " 0 0 1 0 " + (corner.h - corner.r)
                              + "V" + corner.r
                              + "A" + corner.r + " " + corner.r + " 0 0 1 " + corner.r + " 0Z"
                    }
                }
            }

            Item {
                anchors.fill: parent
                opacity: box.off ? 0.5 : 1

                // The store's picture, on a tile of its own colour where it has none.
                Rectangle {
                    x: 16
                    y: 16
                    width: 40
                    height: 40
                    radius: box.modelData.tint ? 20 : 10
                    color: box.modelData.tint ?? "white"

                    Image {
                        anchors.centerIn: parent
                        source: box.modelData.picture
                        readonly property int size: box.modelData.tint ? 24 : 40
                        width: size
                        height: size
                        sourceSize: Qt.size(size * 2, size * 2)
                        fillMode: Image.PreserveAspectFit
                    }
                }
                Column {
                    x: 68
                    y: 14
                    width: parent.width - x - 16
                    spacing: 2

                    Text {
                        width: parent.width
                        elide: Text.ElideRight
                        text: box.modelData.name
                        color: Theme.text
                        font.pixelSize: 19
                        font.bold: true
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        text: box.modelData.about
                        color: Theme.label
                        font.pixelSize: 14
                    }
                }
                // Whether it is set up: a green dot and On, or a red dot and Off; grey while
                // something is being done with it, or where it cannot be used.
                Row {
                    x: 16
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 14
                    width: parent.width - 32
                    spacing: 8

                    readonly property bool working: box.state.includes("…")
                    readonly property color shade: box.off || working ? Theme.muted
                                                   : box.on ? Theme.ok : Theme.danger

                    Rectangle {
                        objectName: "storeDot-" + box.modelData.key
                        anchors.verticalCenter: parent.verticalCenter
                        width: 14
                        height: 14
                        radius: 7
                        color: parent.shade
                    }
                    Text {
                        objectName: "storeState-" + box.modelData.key
                        width: parent.width - 22
                        elide: Text.ElideRight
                        text: box.state !== "" ? box.state : grid.offWord(box.modelData.key)
                        color: parent.shade
                        font.pixelSize: 15
                        font.bold: true
                    }
                }
            }
            // The edge, and the highlight, above the picture.
            Rectangle {
                anchors.fill: parent
                radius: box.radius
                color: "transparent"
                border.color: box.activeFocus ? Theme.focus : Theme.line
                border.width: box.activeFocus ? 4 : 2
            }
            MouseArea {
                id: area

                anchors.fill: parent
                hoverEnabled: !box.off
                onClicked: {
                    box.forceActiveFocus()
                    box.choose()
                }
            }
        }
    }
}
