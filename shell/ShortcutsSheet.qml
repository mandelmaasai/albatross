pragma ComponentBehavior: Bound

import QtQuick
import "shortcuts.js" as Shortcuts

// Keyboard shortcuts, under the ? of each app: the app's own keys first, then those
// that are the same everywhere. While a game controller is connected its buttons are
// there too, last and with the signs of that controller, so that nobody at a keyboard
// looks for a button X. Up and Down move the list, Esc closes it.
Sheet {
    id: sheet

    property string app

    signal closed()

    function begin() {
        visible = true
        scroller.forceActiveFocus()
    }

    readonly property string pad: Gamepad.connected.length > 0 ? Gamepad.connected[0].kind : ""
    readonly property var groups: {
        const keyRows = rows => rows.map(row => ({ ways: row.keys, text: row.text }))
        const found = [{ title: app, rows: keyRows(Shortcuts.of(app)) },
                       { title: "Everywhere", rows: keyRows(Shortcuts.everywhere) }]
        if (pad !== "")
            found.push({ title: "Game controller",
                         rows: Shortcuts.buttons(pad).map(row => ({ ways: [[row.sign]], text: row.text })) })
        return found.filter(group => group.rows.length > 0)
    }

    objectName: "shortcutsSheet"
    title: "Keyboard shortcuts"
    closable: true
    closeName: "shortcutsClose"
    panelWidth: 620
    panelHeight: Math.min(620, 64 + list.implicitHeight + 24)
    onDismissed: {
        visible = false
        closed()
    }

    ReadingArea {
        id: scroller

        anchors.fill: parent
        objectName: "shortcutsList"
        contentHeight: list.implicitHeight

        Column {
            id: list

            width: scroller.width - 16
            spacing: 22

            Repeater {
                model: sheet.groups

                delegate: Column {
                    id: group

                    required property var modelData

                    objectName: "shortcuts-" + modelData.title
                    width: list.width
                    spacing: 6

                    Text {
                        text: group.modelData.title
                        color: Theme.text
                        font.pixelSize: 18
                        font.bold: true
                    }
                    Repeater {
                        model: group.modelData.rows

                        delegate: Item {
                            id: row

                            required property var modelData

                            width: group.width
                            height: Math.max(44, words.implicitHeight + 12)

                            Row {
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: 6

                                Repeater {
                                    model: row.modelData.ways

                                    delegate: Row {
                                        id: way

                                        required property var modelData

                                        spacing: 4

                                        Repeater {
                                            model: way.modelData

                                            // A key, as it looks on a keyboard.
                                            delegate: Rectangle {
                                                required property string modelData

                                                width: Math.max(34, cap.implicitWidth + 18)
                                                height: 34
                                                radius: 8
                                                color: Theme.hover
                                                border.color: Theme.edge
                                                border.width: 1

                                                Text {
                                                    id: cap

                                                    objectName: "shortcutKey"
                                                    anchors.centerIn: parent
                                                    text: parent.modelData
                                                    color: Theme.text
                                                    font.pixelSize: 15
                                                    font.weight: Font.Medium
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            Text {
                                id: words

                                x: Math.round(parent.width * 0.45)
                                width: parent.width - x
                                anchors.verticalCenter: parent.verticalCenter
                                wrapMode: Text.Wrap
                                text: row.modelData.text
                                color: Theme.label
                                font.pixelSize: 17
                            }
                        }
                    }
                }
            }
        }
    }
}
