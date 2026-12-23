pragma ComponentBehavior: Bound

import QtQuick

// Chooses the time zone: a part of the world, and then a place in it. Only
// pressing, no writing, so that it works with a finger alone; the installation
// is to use it too. Left and Right go to the part of the world beside, Up and
// Down through the places, and Enter chooses.
Sheet {
    id: sheet

    property string region: "Europe"
    readonly property var places: TimeZones.places(region)
    // Moves on now and then, so that the times shown follow the clock.
    property int tick: 0

    // The window was closed, whether a place was chosen or not.
    signal closed()

    function begin() {
        region = TimeZones.regionOf(TimeZones.zone) || "Europe"
        visible = true
        showCurrent()
        list.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    // The place of the zone in use, or the first.
    function showCurrent() {
        const index = places.findIndex(place => place.zone === TimeZones.zone)
        list.currentIndex = Math.max(0, index)
        list.positionViewAtIndex(list.currentIndex, ListView.Center)
    }

    function choose(region) {
        sheet.region = region
        showCurrent()
    }

    function step(direction) {
        const all = TimeZones.regions()
        const index = all.findIndex(entry => entry.key === region) + direction
        if (index >= 0 && index < all.length)
            choose(all[index].key)
    }

    function pick(zone) {
        TimeZones.setZone(zone)
        close()
    }

    objectName: "timeZoneSheet"
    title: "Choose a time zone"
    panelWidth: 680
    // Tall enough for the maps and some places under them, and still on a small screen.
    panelHeight: 720
    closable: true
    closeName: "closeTimeZone"
    onDismissed: close()

    Timer {
        interval: 20000
        running: sheet.visible
        repeat: true
        onTriggered: sheet.tick++
    }

    // The parts of the world, each with its map, three in a row.
    Grid {
        id: regions

        width: parent.width
        columns: 3
        spacing: 10

        Repeater {
            model: TimeZones.regions()

            delegate: PictureChoice {
                required property var modelData

                objectName: "region-" + modelData.key
                width: (regions.width - 2 * regions.spacing) / 3
                height: 96
                beside: true
                fill: false
                text: modelData.name
                source: "images/regions/" + modelData.key.toLowerCase() + ".svg"
                checked: sheet.region === modelData.key
                onClicked: {
                    sheet.choose(modelData.key)
                    list.forceActiveFocus()
                }
                Keys.onDownPressed: list.forceActiveFocus()
            }
        }
    }

    Text {
        id: help

        anchors.top: regions.bottom
        anchors.topMargin: 12
        width: parent.width
        wrapMode: Text.Wrap
        text: "Press the place where you are, or a place near it."
        color: Theme.muted
        font.pixelSize: 15
    }

    ListView {
        id: list

        objectName: "timeZoneList"
        anchors.top: help.bottom
        anchors.topMargin: 8
        anchors.bottom: parent.bottom
        width: parent.width
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        highlightMoveDuration: 0
        model: sheet.places

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                    || event.key === Qt.Key_Space) {
                const place = sheet.places[currentIndex]
                if (place && !event.isAutoRepeat)
                    sheet.pick(place.zone)
            } else if (event.key === Qt.Key_Left) {
                sheet.step(-1)
            } else if (event.key === Qt.Key_Right) {
                sheet.step(1)
            } else {
                return
            }
            event.accepted = true
        }

        delegate: Rectangle {
            id: row

            required property int index
            required property var modelData
            readonly property string zone: modelData.zone
            readonly property bool inUse: modelData.zone === TimeZones.zone

            objectName: "zone-" + modelData.zone
            width: ListView.view.width
            height: 60
            radius: 8
            color: inUse ? Theme.accentSoft : area.containsMouse ? Theme.hover : "transparent"
            border.color: Theme.focus
            border.width: ListView.isCurrentItem && list.activeFocus ? 3 : 0

            // The flag, drawn by the colour emoji font.
            Text {
                id: flag

                x: 14
                anchors.verticalCenter: parent.verticalCenter
                width: 36
                text: row.modelData.flag
                font.pixelSize: 26
            }
            Column {
                anchors.left: flag.right
                anchors.leftMargin: 10
                anchors.verticalCenter: parent.verticalCenter
                width: time.x - x - 12

                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: row.modelData.country
                    color: row.inUse ? Theme.accent : Theme.text
                    font.pixelSize: 18
                }
                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: row.modelData.city
                    color: Theme.muted
                    font.pixelSize: 15
                }
            }
            Text {
                id: time

                anchors.right: parent.right
                anchors.rightMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                text: sheet.tick >= 0 ? TimeZones.timeIn(row.modelData.zone, Prefs.clock24) : ""
                color: Theme.label
                font.pixelSize: 18
            }
            MouseArea {
                id: area

                anchors.fill: parent
                hoverEnabled: true
                onClicked: sheet.pick(row.modelData.zone)
            }
        }
    }
}
