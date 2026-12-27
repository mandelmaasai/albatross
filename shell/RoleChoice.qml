pragma ComponentBehavior: Bound

import QtQuick
import "roles.js" as Roles

// What a profile may do, as four large boxes, two and two, each with a round picture
// in its own colour, its name and what it means. One that is coming later is greyed and cannot be chosen. The
// arrows go between the boxes; up from the top row and down from the bottom one
// go to the items named.
Grid {
    id: grid

    // The key of the chosen role, or empty.
    property string role: ""
    property Item above: null
    property Item below: null

    // A box was pressed.
    signal chosen(string role)

    function focusChosen() {
        const at = Roles.list.findIndex(entry => entry.key === role)
        boxes.itemAt(Math.max(0, at)).forceActiveFocus()
    }

    columns: 2
    spacing: 12

    Repeater {
        id: boxes

        model: Roles.list

        delegate: Rectangle {
            id: box

            required property var modelData
            required property int index
            readonly property bool later: !!modelData.later
            readonly property bool picked: grid.role === modelData.key

            // Moves among the boxes, two to a row, or out of them.
            function go(step) {
                const next = boxes.itemAt(index + step)
                const out = step < 0 ? grid.above : grid.below
                if (next)
                    next.forceActiveFocus()
                else if (out)
                    out.forceActiveFocus()
            }

            function choose() {
                if (later)
                    return
                grid.role = modelData.key
                grid.chosen(modelData.key)
            }

            objectName: "role-" + modelData.key
            width: (grid.width - grid.spacing) / 2
            height: 140
            radius: 14
            color: later ? Theme.page : picked ? Theme.accentSoft
                                               : area.containsMouse ? Theme.hover : Theme.panel
            border.color: activeFocus ? Theme.focus : picked ? Theme.accent : Theme.line
            border.width: activeFocus ? 4 : 2
            activeFocusOnTab: true

            Keys.onLeftPressed: if (index % 2 === 1) go(-1)
            Keys.onRightPressed: if (index % 2 === 0 && index + 1 < boxes.count) go(1)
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

            Rectangle {
                x: 14
                y: 16
                width: 44
                height: 44
                radius: 22
                color: box.modelData.colour
                opacity: box.later ? 0.5 : 1

                Image {
                    anchors.centerIn: parent
                    source: "images/role-" + box.modelData.key + ".svg"
                    sourceSize: Qt.size(26, 26)
                }
            }
            Column {
                x: 70
                y: 14
                width: parent.width - x - 14
                spacing: 4
                opacity: box.later ? 0.5 : 1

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
                    maximumLineCount: 5
                    elide: Text.ElideRight
                    text: box.modelData.about
                    color: Theme.label
                    font.pixelSize: 14
                }
            }
            MouseArea {
                id: area

                anchors.fill: parent
                hoverEnabled: !box.later
                onClicked: {
                    box.forceActiveFocus()
                    box.choose()
                }
            }
        }
    }
}
