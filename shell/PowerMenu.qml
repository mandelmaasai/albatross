pragma ComponentBehavior: Bound

import QtQuick

// Lock, Sign out, Restart and Shut down, on a band over the home screen, which is
// seen blurred behind it: the same kind of band as the open apps (Switcher). It
// comes when Esc is held on the home screen, or the power button is pressed. Lock
// has the highlight, so Esc held and then Enter locks the computer. A press is
// enough here; it took holding to get here.
FocusScope {
    id: menu

    // The person logged in: their picture, as in Profiles, and name. Without a
    // profile there is nobody to lock for, and no Lock.
    property var avatar: ({})
    property string name
    // The background picture, blurred behind the band when there is no picture
    // of the home screen to blur.
    property url background

    readonly property bool canLock: name !== ""
    readonly property var choices: [
        { key: "lock", name: "Lock" },
        { key: "logout", name: "Sign out" },
        { key: "restart", name: "Restart" },
        { key: "shutdown", name: "Shut down" }
    ]

    signal chosen(string key)
    signal dismissed()

    // "picture" is a small picture of the home screen, or nothing.
    function begin(picture) {
        if (picture)
            frost.image = picture
        else
            frost.source = Qt.resolvedUrl(background)
        visible = true
        buttons.itemAt(canLock ? 0 : 1).forceActiveFocus()
    }

    function close() {
        visible = false
    }

    function choose(key) {
        close()
        chosen(key)
    }

    // The button that is this many columns and rows from another, if it is there.
    function beside(index, columns, rows) {
        const column = index % 2 + columns
        const row = Math.floor(index / 2) + rows
        if (column < 0 || column > 1 || row < 0 || row > 1)
            return null
        const found = buttons.itemAt(row * 2 + column)
        return found && found.enabled ? found : null
    }

    objectName: "powerMenu"
    anchors.fill: parent
    visible: false
    z: 20

    onVisibleChanged: {
        if (visible)
            opening.restart()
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
            target: band
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.ms(160)
        }
        NumberAnimation {
            target: band
            property: "scale"
            from: 0.97
            to: 1
            duration: Theme.ms(200)
            easing.type: Easing.OutCubic
        }
    }

    // Esc closes, also when it was held to get here and is pressed again, but not
    // while it is still held from then. No key goes through to what is underneath.
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape && !event.isAutoRepeat)
            menu.dismissed()
        event.accepted = true
    }

    // What is behind, blurred once as it opens, as the glass by the half circle
    // is: no graphics effects, which an old computer may be slow at.
    Item {
        id: behind

        anchors.fill: parent

        Frost {
            id: frost

            anchors.fill: parent
            round: false
            backdrop: menu
        }
        // Touching beside the band closes it, too.
        Rectangle {
            anchors.fill: parent
            color: Theme.scrim

            MouseArea {
                anchors.fill: parent
                onClicked: menu.dismissed()
            }
        }
    }

    Rectangle {
        id: band

        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: 300
        color: Theme.glass("#e6f8f6f2")

        // A press on the band beside the buttons does nothing.
        MouseArea {
            anchors.fill: parent
        }

        Row {
            anchors.centerIn: parent
            spacing: 64

            // The one logged in.
            Column {
                anchors.verticalCenter: parent.verticalCenter
                visible: menu.name !== ""
                spacing: 12

                Avatar {
                    objectName: "powerMenuAvatar"
                    anchors.horizontalCenter: parent.horizontalCenter
                    size: 170
                    picture: menu.avatar
                    name: menu.name
                }
                Text {
                    objectName: "powerMenuName"
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Math.min(implicitWidth, 260)
                    text: menu.name
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: Theme.text
                    font.pixelSize: 22
                    font.weight: Font.Medium
                }
            }

            Grid {
                anchors.verticalCenter: parent.verticalCenter
                columns: 2
                spacing: 16

                Repeater {
                    id: buttons

                    model: menu.choices

                    delegate: BarButton {
                        id: choice

                        required property var modelData
                        required property int index

                        objectName: "power-" + choice.modelData.key
                        // Greyed out without a profile, so that the others stay where they are.
                        enabled: choice.modelData.key !== "lock" || menu.canLock
                        width: 220
                        height: 60
                        text: choice.modelData.name
                        onClicked: menu.choose(choice.modelData.key)

                        Keys.onPressed: event => {
                            let next = null
                            switch (event.key) {
                            case Qt.Key_Left: next = menu.beside(choice.index, -1, 0); break
                            case Qt.Key_Right: next = menu.beside(choice.index, 1, 0); break
                            case Qt.Key_Up: next = menu.beside(choice.index, 0, -1); break
                            case Qt.Key_Down: next = menu.beside(choice.index, 0, 1); break
                            case Qt.Key_Tab:
                            case Qt.Key_Backtab: {
                                const step = event.key === Qt.Key_Tab ? 1 : -1
                                for (let i = 1; i < 4 && !next; ++i) {
                                    const found = buttons.itemAt((choice.index + step * i + 4) % 4)
                                    if (found.enabled)
                                        next = found
                                }
                                break
                            }
                            default: return
                            }
                            if (next)
                                next.forceActiveFocus()
                            event.accepted = true
                        }
                    }
                }
            }
        }
    }
}
