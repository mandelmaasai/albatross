import QtQuick

// The open apps, as cards on a pane of glass over the screen, to go from one to
// another: the home screen first, then each app, the one used last first. A card
// shows the app's icon and name, which screen it is on, and a small picture of how
// it was left. A window of another program has no picture, since Albatross cannot
// see inside it, and shows its icon. An app that is asleep (Main.qml, trim) looks
// the same, and is opened again when it is chosen. At the bottom of each app is a
// reddish Close, so that any app, the browser and games too, can be closed also
// with a game controller, which leaves the buttons of another program to it
// (decisions.md). With the screens extended (Settings, Display), each card shows
// which screen the app is on, by a picture of the home screen or of an empty
// one, and Switch screen beside Close moves the app to the other screen. The
// home screen stays where it is.
FocusScope {
    id: switcher

    // Each: kind ("home", "own", "other" or "asleep"), name, picture (the icon),
    // thumb (how it looked, or empty), current, place (the screen it is on, with
    // the screens extended: "Home screen" or the other one's name), home (it is on
    // the home screen), and what is needed to go there (key for an app of
    // Albatross's or one asleep, id for a window).
    property var entries: []
    // The background picture, blurred behind the glass when there is no picture
    // of the screen to blur.
    property url background
    readonly property int count: entries.length
    readonly property real gap: 20
    readonly property real cardWidth: Math.max(150, Math.min(340,
            (width - 160 - (count - 1) * gap) / Math.max(1, count)))
    // Switch screen and Close side by side, where the card is wide enough;
    // otherwise Close over Switch screen.
    readonly property bool wide: cardWidth >= 300
    readonly property real thumbHeight: Math.round((cardWidth - 24) * 0.56)
    // Switch screen is there on each card, and each card tells which screen the
    // app is on.
    property bool canMove: false
    readonly property real buttonsHeight: canMove && !wide ? 104 : 48
    readonly property real cardHeight: 60 + thumbHeight + 14 + buttonsHeight + 14
    // Opened by Alt+Tab, with Alt still held: letting go of it takes the card
    // that has the keyboard, as on other computers.
    property bool byAltTab: false

    signal picked(var entry)
    signal dismissed()
    // Close was pressed under an app.
    signal closeAsked(var entry)
    // Switch screen was pressed under an app.
    signal moveAsked(var entry)

    // Shows the cards, with the keyboard on the app one is in, so that it is
    // clear where one is (the developer's wish, 2026-12-29); by Alt+Tab, on the
    // one used before it, as on other computers. "picture" is a small picture of
    // the screen, to be seen blurred behind the glass, or nothing for the background.
    function begin(picture) {
        if (picture)
            shot.image = picture
        else
            plain.source = Qt.resolvedUrl(background)
        shot.visible = !!picture
        visible = true
        let index = byAltTab ? entries.findIndex((entry, i) => i > 0 && !entry.current)
                             : entries.findIndex(entry => entry.current)
        if (index < 0)
            index = 0
        cards.itemAt(index).card.forceActiveFocus()
    }

    // Alt+Tab again: the next card, and after the last the first.
    function next() {
        if (count === 0)
            return
        let at = -1
        for (let i = 0; i < count; ++i) {
            if (cards.itemAt(i)?.card.activeFocus)
                at = i
        }
        cards.itemAt((at + 1) % count).card.forceActiveFocus()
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
        else if (item.mover.visible)
            item.mover.forceActiveFocus()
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
        else
            byAltTab = false
    }

    Keys.onReleased: event => {
        if (event.key !== Qt.Key_Alt || !byAltTab)
            return
        byAltTab = false
        for (let i = 0; i < count; ++i) {
            if (cards.itemAt(i)?.card.activeFocus) {
                switcher.picked(entries[i])
                break
            }
        }
        event.accepted = true
    }

    ParallelAnimation {
        id: opening

        NumberAnimation {
            target: behind
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.ms(140)
        }
        NumberAnimation {
            target: pane
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.ms(160)
        }
        NumberAnimation {
            target: pane
            property: "scale"
            from: 0.97
            to: 1
            duration: Theme.ms(200)
            easing.type: Easing.OutCubic
        }
    }

    // Esc closes, and no key goes through to what is underneath.
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape && !event.isAutoRepeat)
            switcher.dismissed()
        event.accepted = true
    }


    // What is behind, blurred once as it opens, as the glass by the half circle
    // is: no graphics effects, which an old computer may be slow at. Touching
    // beside the cards closes it.
    Item {
        id: behind

        anchors.fill: parent

        Frost {
            id: plain

            anchors.fill: parent
            round: false
            backdrop: switcher
            visible: !shot.visible
        }
        Frost {
            id: shot

            anchors.fill: parent
            round: false
            backdrop: switcher
            visible: false
        }
        Rectangle {
            anchors.fill: parent
            color: "#33222222"
        }
        MouseArea {
            anchors.fill: parent
            onClicked: switcher.dismissed()
        }
    }

    // The pane of glass the cards are on. Esc, the gamepad's B or touching beside the
    // cards goes back to where one was.
    Rectangle {
        id: pane

        anchors.centerIn: parent
        width: Math.min(parent.width - 32, row.width + 64)
        height: 96 + switcher.cardHeight + 32
        radius: 32
        color: Theme.glass("#b3f5f5f4")
        border.color: "#99ffffff"
        border.width: 2

        MouseArea {
            anchors.fill: parent
            onClicked: switcher.dismissed()
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 30
            text: "Where do you want to go?"
            color: Theme.text
            font.pixelSize: 30
            font.weight: Font.Medium
        }

        Row {
            id: row

            anchors.horizontalCenter: parent.horizontalCenter
            y: 96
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
                    property alias mover: mover

                    width: switcher.cardWidth
                    height: switcher.cardHeight

                    // A soft glow round the card that has the keyboard.
                    Rectangle {
                        anchors.fill: card
                        anchors.margins: -7
                        radius: card.radius + 7
                        color: "transparent"
                        border.color: Theme.focus
                        border.width: 6
                        opacity: 0.3
                        visible: card.activeFocus
                    }

                    Rectangle {
                        id: card

                        readonly property var modelData: slot.modelData
                        readonly property int index: slot.index
                        readonly property bool home: modelData.kind === "home"

                        objectName: "switch-" + modelData.name
                        anchors.fill: parent
                        radius: 20
                        color: Theme.glass(area.containsMouse ? "#f2f0ece6" : "#f2f8f6f2")
                        // The ring is where the keyboard or gamepad is, and only one has it.
                        border.color: activeFocus ? Theme.focus : "#ccffffff"
                        border.width: activeFocus ? 4 : 1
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
                                if (closer.visible)
                                    closer.forceActiveFocus()
                                else if (mover.visible)
                                    mover.forceActiveFocus()
                            } else if (key !== Qt.Key_Tab && key !== Qt.Key_Backtab) {
                                return
                            }
                            event.accepted = key !== Qt.Key_Tab && key !== Qt.Key_Backtab
                        }

                        MouseArea {
                            id: area

                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: switcher.picked(card.modelData)
                        }

                        Image {
                            id: icon

                            x: 16
                            y: 12
                            width: 36
                            height: 36
                            source: card.modelData.picture
                            sourceSize: Qt.size(72, 72)
                            fillMode: Image.PreserveAspectFit
                            // The mark is light, for a dark disc.
                            visible: !card.home
                        }
                        Rectangle {
                            x: 16
                            y: 12
                            width: 36
                            height: 36
                            radius: 18
                            color: Theme.night
                            visible: card.home

                            Image {
                                anchors.centerIn: parent
                                source: card.modelData.picture
                                sourceSize: Qt.size(22, 22)
                            }
                        }
                        // Which screen the app is on, with the screens extended: the
                        // home screen, or the other one by its name.
                        Rectangle {
                            id: screenTag

                            readonly property string place: card.modelData.place ?? ""
                            readonly property bool home: card.modelData.home === true

                            objectName: "screenOf-" + card.modelData.name
                            anchors.right: parent.right
                            anchors.rightMargin: 12
                            y: 15
                            visible: switcher.canMove && place !== ""
                            width: Math.min(tagText.implicitWidth, card.width * 0.4) + 50
                            height: 30
                            radius: 15
                            color: "#e6e4e1"

                            Image {
                                objectName: "screenPicture-" + card.modelData.name
                                x: 9
                                anchors.verticalCenter: parent.verticalCenter
                                source: screenTag.home ? "images/screen-home.svg" : "images/screen-other.svg"
                                sourceSize: Qt.size(24, 20)
                            }
                            Text {
                                id: tagText

                                x: 40
                                width: parent.width - 50
                                anchors.verticalCenter: parent.verticalCenter
                                // A screen's name is its maker's.
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                text: screenTag.place
                                color: Theme.label
                                font.pixelSize: 14
                                font.weight: Font.Medium
                            }
                        }
                        Text {
                            anchors.left: icon.right
                            anchors.leftMargin: 12
                            anchors.right: screenTag.visible ? screenTag.left : parent.right
                            anchors.rightMargin: screenTag.visible ? 8 : 16
                            y: 12
                            height: 36
                            verticalAlignment: Text.AlignVCenter
                            // The names of windows are chosen by their programs.
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            text: card.modelData.name
                            color: Theme.text
                            font.pixelSize: 19
                            font.weight: Font.Medium
                        }

                        // How the app was left, or its icon on a light field where it
                        // cannot be seen.
                        Rectangle {
                            x: 12
                            y: 60
                            width: parent.width - 24
                            height: switcher.thumbHeight
                            radius: 12
                            clip: true
                            color: Theme.panel
                            border.color: Theme.line

                            Image {
                                anchors.fill: parent
                                anchors.margins: 1
                                visible: !!card.modelData.thumb
                                source: card.modelData.thumb ?? ""
                                // The background is a large picture, which is not to be held whole.
                                sourceSize.width: 640
                                fillMode: Image.PreserveAspectCrop
                                asynchronous: true
                                cache: false
                            }
                            Image {
                                anchors.centerIn: parent
                                visible: !card.modelData.thumb
                                source: card.modelData.picture
                                sourceSize: Qt.size(160, 160)
                                width: Math.min(96, parent.height - 24)
                                height: width
                                fillMode: Image.PreserveAspectFit
                            }
                        }
                    }

                    // At the bottom of the card: Switch screen and Close side by side,
                    // or Close over Switch screen where the card is narrow. Home has
                    // neither: it stays on its screen.
                    Item {
                        x: 12
                        y: 60 + switcher.thumbHeight + 14
                        width: parent.width - 24
                        height: switcher.buttonsHeight

                        // Moves the app to the other screen.
                        BarButton {
                            id: mover

                            objectName: "moveApp-" + slot.modelData.name
                            visible: switcher.canMove && slot.canClose && slot.modelData.kind !== "asleep"
                            x: 0
                            y: switcher.wide ? 0 : 56
                            width: switcher.wide ? parent.width - closer.width - 10 : parent.width
                            primary: true
                            // The two screens, with an arrow to the one it goes to; where
                            // the card is narrow, the words alone.
                            symbol: switcher.cardWidth < 250 ? ""
                                    : slot.modelData.home === false ? "images/screen-to-home-light.svg"
                                    : "images/screen-to-other-light.svg"
                            symbolWidth: 44
                            text: "Switch screen"
                            onClicked: switcher.moveAsked(slot.modelData)
                            Keys.onUpPressed: (!switcher.wide && closer.visible ? closer : card).forceActiveFocus()
                            Keys.onLeftPressed: slot.beside(-1, "mover")
                            Keys.onRightPressed: {
                                if (switcher.wide && closer.visible)
                                    closer.forceActiveFocus()
                                else
                                    slot.beside(1, "mover")
                            }
                        }
                        // Closes the app, as when its albatross is held: Diggy writes an
                        // open document first, and another program is asked to close.
                        BarButton {
                            id: closer

                            objectName: "closeApp-" + slot.modelData.name
                            visible: slot.canClose
                            x: switcher.wide && switcher.canMove ? parent.width - width : 0
                            y: 0
                            width: !switcher.wide ? parent.width
                                   : switcher.canMove ? Math.max(110, Math.round((parent.width - 10) * 0.36))
                                   : parent.width
                            danger: true
                            text: "Close"
                            onClicked: switcher.closeAsked(slot.modelData)
                            Keys.onUpPressed: card.forceActiveFocus()
                            Keys.onDownPressed: {
                                if (!switcher.wide && mover.visible)
                                    mover.forceActiveFocus()
                            }
                            Keys.onLeftPressed: {
                                if (switcher.wide && mover.visible)
                                    mover.forceActiveFocus()
                                else
                                    slot.beside(-1, "closer")
                            }
                            Keys.onRightPressed: slot.beside(1, "closer")
                        }
                    }

                    // Along the buttons to the card beside: the button nearest in
                    // its row, or its card if it has none (Home has no Close).
                    function beside(step, from) {
                        const next = cards.itemAt(slot.index + step)
                        if (!next)
                            return
                        let order = switcher.wide ? (step > 0 ? [next.mover, next.closer]
                                                              : [next.closer, next.mover])
                                                  : (from === "closer" ? [next.closer, next.mover]
                                                                       : [next.mover, next.closer])
                        const button = order.find(found => found.visible)
                        if (button)
                            button.forceActiveFocus()
                        else
                            next.card.forceActiveFocus()
                    }
                }
            }
        }
    }
}
