pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// A small list that comes out under a button in an app's top bar, its right edge
// under the button's: the help's (HelpButton), and later the gear's. It lies over the
// whole window, so that it is above the app whatever is drawn after the bar, and a
// press beside the list puts it away. Up and Down go along it, Enter chooses, Esc
// and Up from the first go back to the button. One that is not there yet is grey,
// with "(Later)" after it, and does nothing.
FocusScope {
    id: menu

    // The button it comes out under, and goes back to.
    property Item from: null
    // {key, label, symbol, later}, or {line: true} for a line between.
    property var entries: []
    readonly property bool shown: visible
    // The widest row, which the list is made as wide as.
    property real widest: 0
    // The bottom right corner of the button, where the list's top right is.
    property point corner

    signal chosen(string key)

    function open() {
        if (!from || !from.Window.contentItem)
            return
        parent = from.Window.contentItem
        corner = from.mapToItem(parent, from.width, from.height)
        visible = true
        rows.itemAt(firstRow())?.forceActiveFocus()
    }

    function close() {
        if (!visible)
            return
        visible = false
        from?.forceActiveFocus()
    }

    function firstRow() {
        return entries.findIndex(entry => !entry.line)
    }

    // The next row that is not a line, from index, in the direction step.
    function go(index, step) {
        for (let at = index + step; at >= 0 && at < entries.length; at += step) {
            if (!entries[at].line) {
                rows.itemAt(at).forceActiveFocus()
                return
            }
        }
        if (step < 0)
            close()
    }

    anchors.fill: parent
    visible: false
    z: 1000

    // Away when the keys leave it, as when something else is pressed.
    onActiveFocusChanged: {
        if (!activeFocus)
            Qt.callLater(() => {
                if (!menu.activeFocus)
                    menu.visible = false
            })
    }
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) {
            if (!event.isAutoRepeat)
                menu.close()
            event.accepted = true
        }
    }

    MouseArea {
        objectName: "dropMenuBeside"
        anchors.fill: parent
        onClicked: menu.close()
    }

    Rectangle {
        id: panel

        objectName: "dropMenu"
        x: Math.max(8, menu.corner.x - width)
        y: menu.corner.y + 8
        width: Math.max(220, menu.widest + 16)
        height: list.implicitHeight + 16
        radius: Theme.cardRadius
        color: Theme.panel
        border.color: Theme.line
        border.width: 2

        Shadow {}

        // Not through to the press beside it.
        MouseArea {
            anchors.fill: parent
        }

        Column {
            id: list

            x: 8
            y: 8

            Repeater {
                id: rows

                model: menu.entries

                delegate: Item {
                    id: row

                    required property var modelData
                    required property int index
                    readonly property bool line: modelData.line === true
                    readonly property bool later: modelData.later === true

                    objectName: line ? "" : "menu-" + modelData.key
                    implicitWidth: line ? 0 : label.x + label.implicitWidth + 20
                    width: panel.width - 16
                    height: line ? 17 : 52
                    activeFocusOnTab: false
                    onImplicitWidthChanged: menu.widest = Math.max(menu.widest, implicitWidth)
                    Component.onCompleted: menu.widest = Math.max(menu.widest, implicitWidth)
                    Accessible.role: line ? Accessible.Separator : Accessible.MenuItem
                    Accessible.name: line ? "" : modelData.label + (later ? " (Later)" : "")

                    Keys.onUpPressed: menu.go(index, -1)
                    Keys.onDownPressed: menu.go(index, 1)
                    Keys.onTabPressed: menu.go(index, 1)
                    Keys.onBacktabPressed: menu.go(index, -1)
                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                                || event.key === Qt.Key_Space) {
                            if (!event.isAutoRepeat)
                                row.use()
                            event.accepted = true
                        }
                    }

                    function use() {
                        if (later || line)
                            return
                        menu.visible = false
                        menu.from?.forceActiveFocus()
                        menu.chosen(modelData.key)
                    }

                    Rectangle {
                        visible: row.line
                        x: 12
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 24
                        height: 2
                        color: Theme.line
                    }

                    // The ring is where the keys are; the pointer only fills.
                    Rectangle {
                        visible: !row.line
                        anchors.fill: parent
                        radius: 12
                        color: area.containsMouse && !row.later ? Theme.hover : "transparent"
                        border.color: Theme.focus
                        border.width: row.activeFocus ? 3 : 0
                    }
                    Image {
                        visible: !row.line
                        x: 14
                        anchors.verticalCenter: parent.verticalCenter
                        source: row.line ? "" : row.modelData.symbol ?? ""
                        sourceSize: Qt.size(22 * Pixels.stage, 22 * Pixels.stage)
                        width: 22
                        height: 22
                        opacity: row.later ? 0.45 : 1
                    }
                    Text {
                        id: label

                        visible: !row.line
                        x: 48
                        anchors.verticalCenter: parent.verticalCenter
                        text: row.line ? "" : row.modelData.label
                              + (row.later ? "  <font color=\"" + Theme.muted + "\">(Later)</font>" : "")
                        textFormat: Text.StyledText
                        color: row.later ? Theme.muted : Theme.text
                        font.pixelSize: 18
                    }
                    MouseArea {
                        id: area

                        anchors.fill: parent
                        enabled: !row.line
                        hoverEnabled: true
                        onClicked: {
                            row.forceActiveFocus()
                            row.use()
                        }
                    }
                }
            }
        }
    }
}
