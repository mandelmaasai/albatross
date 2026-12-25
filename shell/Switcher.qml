import QtQuick

// The open apps, as a row of cards over the screen, to go from one to another:
// the home screen first, then each app, the one used last first. A card shows
// the app's icon and name and a small picture of how it was left. A window of
// another program has no picture, since Albatross cannot see inside it. An app
// that is asleep (Main.qml, trim) looks the same, and is opened again when it is
// chosen. Under each app is a reddish Close, so that any app, the browser and
// games too, can be closed also with a game controller, which leaves the buttons
// of another program to it (decisions.md).
FocusScope {
    id: switcher

    // Each: kind ("home", "own", "other" or "asleep"), name, picture (the icon),
    // thumb (how it looked, or empty), current, and what is needed to go there
    // (key for an app of Albatross's or one asleep, id for a window).
    property var entries: []
    readonly property int count: entries.length
    readonly property real gap: 16
    readonly property real cardWidth: Math.max(120, Math.min(260,
            (width - 64 - (count - 1) * gap) / Math.max(1, count)))
    readonly property real thumbHeight: Math.round(cardWidth * 0.625)
    readonly property real cardHeight: 52 + thumbHeight + 8
    // The Close under a card.
    readonly property real closeHeight: 56

    signal picked(var entry)
    signal dismissed()
    // Close was pressed under an app.
    signal closeAsked(var entry)

    // Shows the cards, with the keyboard on the one most likely to be wanted:
    // the one used before this.
    function begin() {
        visible = true
        let index = entries.findIndex((entry, i) => i > 0 && !entry.current)
        if (index < 0)
            index = 0
        cards.itemAt(index).card.forceActiveFocus()
    }

    // After an app was closed: the cards that are left, with the keyboard on the
    // Close where it was, or the one before it, or the card if none is left.
    function update(list, index) {
        entries = list
        const at = Math.min(index, count - 1)
        const item = cards.itemAt(at)
        if (!item)
            return
        if (item.canClose)
            item.closer.forceActiveFocus()
        else
            item.card.forceActiveFocus()
    }

    objectName: "switcher"
    anchors.fill: parent
    visible: false
    z: 20

    // Comes softly, and short.
    onVisibleChanged: {
        if (visible)
            opening.restart()
    }

    ParallelAnimation {
        id: opening

        NumberAnimation {
            target: scrim
            property: "opacity"
            from: 0
            to: 1
            duration: 140
        }
        NumberAnimation {
            target: band
            property: "opacity"
            from: 0
            to: 1
            duration: 160
        }
        NumberAnimation {
            target: band
            property: "scale"
            from: 0.97
            to: 1
            duration: 200
            easing.type: Easing.OutCubic
        }
    }

    // Esc closes, and no key goes through to what is underneath.
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape && !event.isAutoRepeat)
            switcher.dismissed()
        event.accepted = true
    }

    // Touching beside the cards closes it, too.
    Rectangle {
        id: scrim

        anchors.fill: parent
        color: Theme.scrim

        MouseArea {
            anchors.fill: parent
            onClicked: switcher.dismissed()
        }
    }

    Rectangle {
        id: band

        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: switcher.cardHeight + switcher.closeHeight + 150
        color: "#e6f5f5f4"

        MouseArea {
            anchors.fill: parent
            onClicked: switcher.dismissed()
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 22
            text: "Where do you want to go?"
            color: Theme.text
            font.pixelSize: 22
            font.weight: Font.Medium
        }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 66
            spacing: switcher.gap

            Repeater {
                id: cards

                model: switcher.entries

                delegate: Item {
                    id: slot

                    required property var modelData
                    required property int index
                    readonly property bool canClose: modelData.kind !== "home"
                    property alias card: card
                    property alias closer: closer

                    width: switcher.cardWidth
                    height: switcher.cardHeight + switcher.closeHeight

                    Rectangle {
                        id: card

                        readonly property var modelData: slot.modelData
                        readonly property int index: slot.index
                        readonly property bool home: modelData.kind === "home"

                        objectName: "switch-" + modelData.name
                        width: switcher.cardWidth
                        height: switcher.cardHeight
                        radius: 14
                        color: area.containsMouse ? Theme.hover : Theme.panel
                        // The ring is where the keyboard or gamepad is, and only one has it.
                        border.color: activeFocus ? Theme.focus : Theme.edge
                        border.width: activeFocus ? 5 : 2
                        activeFocusOnTab: true

                        Keys.onPressed: event => {
                            const key = event.key
                            if (key === Qt.Key_Return || key === Qt.Key_Enter || key === Qt.Key_Space) {
                                if (!event.isAutoRepeat)
                                    switcher.picked(card.modelData)
                            } else if (key === Qt.Key_Right || key === Qt.Key_Left) {
                                const next = cards.itemAt(card.index + (key === Qt.Key_Right ? 1 : -1))
                                if (next)
                                    next.card.forceActiveFocus()
                            } else if (key === Qt.Key_Down) {
                                if (slot.canClose)
                                    closer.forceActiveFocus()
                                else
                                    backButton.forceActiveFocus()
                            } else if (key !== Qt.Key_Tab && key !== Qt.Key_Backtab) {
                                return
                            }
                            event.accepted = key !== Qt.Key_Tab && key !== Qt.Key_Backtab
                        }

                        Image {
                            id: icon

                            x: 14
                            y: 10
                            width: 32
                            height: 32
                            source: card.modelData.picture
                            sourceSize: Qt.size(64, 64)
                            fillMode: Image.PreserveAspectFit
                            // The mark is light, for a dark disc.
                            visible: !card.home
                        }
                        Rectangle {
                            x: 14
                            y: 10
                            width: 32
                            height: 32
                            radius: 16
                            color: Theme.night
                            visible: card.home

                            Image {
                                anchors.centerIn: parent
                                source: card.modelData.picture
                                sourceSize: Qt.size(20, 20)
                            }
                        }
                        Text {
                            anchors.left: icon.right
                            anchors.leftMargin: 10
                            anchors.right: parent.right
                            anchors.rightMargin: 14
                            y: 10
                            height: 32
                            verticalAlignment: Text.AlignVCenter
                            // The names of windows are chosen by their programs.
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            text: card.modelData.name
                            color: Theme.text
                            font.pixelSize: 17
                            font.weight: Font.Medium
                        }

                        // How the app was left, or its icon where it cannot be seen.
                        Rectangle {
                            x: 8
                            y: 52
                            width: parent.width - 16
                            height: switcher.thumbHeight
                            radius: 8
                            clip: true
                            color: Theme.page
                            border.color: Theme.line

                            Image {
                                anchors.fill: parent
                                anchors.margins: 1
                                visible: card.modelData.thumb !== ""
                                source: card.modelData.thumb
                                // The background is a large picture, which is not to be held whole.
                                sourceSize.width: 640
                                fillMode: Image.PreserveAspectCrop
                                asynchronous: true
                                cache: false
                            }
                            Image {
                                anchors.centerIn: parent
                                visible: card.modelData.thumb === ""
                                source: card.modelData.picture
                                sourceSize: Qt.size(96, 96)
                                width: Math.min(64, parent.height - 16)
                                height: width
                                fillMode: Image.PreserveAspectFit
                            }
                            Text {
                                anchors.bottom: parent.bottom
                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.bottomMargin: 6
                                visible: card.modelData.current
                                text: "You are here"
                                color: Theme.muted
                                font.pixelSize: 12
                            }
                        }

                        MouseArea {
                            id: area

                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: switcher.picked(card.modelData)
                        }
                    }

                    // Closes the app, as when its albatross is held: Diggy writes an
                    // open document first, and another program is asked to close.
                    BarButton {
                        id: closer

                        objectName: "closeApp-" + slot.modelData.name
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        visible: slot.canClose
                        danger: true
                        text: "Close"
                        onClicked: switcher.closeAsked(slot.modelData)
                        Keys.onUpPressed: card.forceActiveFocus()
                        Keys.onDownPressed: backButton.forceActiveFocus()
                        Keys.onLeftPressed: slot.beside(-1)
                        Keys.onRightPressed: slot.beside(1)
                    }

                    // Along the row of Close: to the one beside, or its card if it
                    // has none (Home).
                    function beside(step) {
                        const next = cards.itemAt(slot.index + step)
                        if (next)
                            (next.canClose ? next.closer : next.card).forceActiveFocus()
                    }
                }
            }
        }

        // Back to where one was, as Esc and pressing beside the cards.
        BarButton {
            id: backButton

            objectName: "closeSwitcher"
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 12
            text: "Back"
            Keys.onUpPressed: cards.itemAt(0).card.forceActiveFocus()
            onClicked: switcher.dismissed()
        }
    }
}
