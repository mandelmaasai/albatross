pragma ComponentBehavior: Bound

import QtQuick
import "assistants.js" as AssistantList

// Claude and ChatGPT as two large boxes side by side, each with its picture, its
// maker and whether its app is installed: in the window of the AI button on the
// home screen (AssistantSheet.qml) and in Settings, AI assistants. Pressing one
// chooses it. Left and Right go between them; Up and Down lead out.
Row {
    id: boxes

    // Where Up and Down lead.
    property Item up: null
    property Item down: null

    // A box was pressed: "claude" or "chatgpt".
    signal chosen(string key)

    // Whether the app is there, however it was installed.
    function installed(key) {
        const one = AssistantList.find(key)
        return one !== null && Packages.installed.some(app => app.id === one.package)
    }

    // What is said under the name.
    function stateOf(key) {
        if (Assistants.working === key) {
            if (Assistants.removing)
                return "Removing…"
            return Assistants.begun ? "Installing…" + (Assistants.percent >= 0 ? " " + Assistants.percent + "%" : "")
                                    : "Installing…"
        }
        if (!installed(key))
            return "Not installed"
        const one = AssistantList.find(key)
        return Prefs[one.ask] ? "Installed · Ask on" : "Installed"
    }

    function focusBox(key) {
        const at = AssistantList.list.findIndex(one => one.key === key)
        repeater.itemAt(Math.max(0, at)).forceActiveFocus()
    }

    spacing: 12

    Repeater {
        id: repeater

        model: AssistantList.list

        delegate: Rectangle {
            id: box

            required property var modelData
            required property int index
            readonly property string state: boxes.stateOf(modelData.key)
            readonly property bool working: state.includes("…")
            readonly property bool there: boxes.installed(modelData.key)

            objectName: "assistant-" + modelData.key
            width: (boxes.width - boxes.spacing) / 2
            height: 132
            radius: 14
            color: area.containsMouse ? Theme.hover : Theme.panel
            border.color: activeFocus ? Theme.focus : Theme.line
            border.width: activeFocus ? 4 : 2
            activeFocusOnTab: true

            Keys.onLeftPressed: event => {
                if (index > 0)
                    repeater.itemAt(index - 1).forceActiveFocus()
                else
                    event.accepted = false
            }
            Keys.onRightPressed: event => {
                if (index < repeater.count - 1)
                    repeater.itemAt(index + 1).forceActiveFocus()
                else
                    event.accepted = false
            }
            Keys.onUpPressed: event => {
                if (boxes.up)
                    boxes.up.forceActiveFocus()
                else
                    event.accepted = false
            }
            Keys.onDownPressed: event => {
                if (boxes.down)
                    boxes.down.forceActiveFocus()
                else
                    event.accepted = false
            }
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                        || event.key === Qt.Key_Space) {
                    if (!event.isAutoRepeat)
                        boxes.chosen(box.modelData.key)
                    event.accepted = true
                }
            }

            Image {
                x: 16
                y: 16
                width: 44
                height: 44
                source: box.modelData.picture
                sourceSize: Qt.size(44 * Pixels.stage, 44 * Pixels.stage)
            }
            Column {
                x: 72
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
                    elide: Text.ElideRight
                    text: "From " + box.modelData.maker
                    color: Theme.label
                    font.pixelSize: 14
                }
            }
            // A green dot when the app is there, grey while something is done with it.
            Row {
                x: 16
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 14
                width: parent.width - 32
                spacing: 8

                readonly property color shade: box.working ? Theme.muted : box.there ? Theme.ok : Theme.muted

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 14
                    height: 14
                    radius: 7
                    color: parent.shade
                }
                Text {
                    objectName: "assistantState-" + box.modelData.key
                    width: parent.width - 22
                    elide: Text.ElideRight
                    text: box.state
                    color: parent.shade
                    font.pixelSize: 15
                    font.bold: true
                }
            }
            MouseArea {
                id: area

                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    box.forceActiveFocus()
                    boxes.chosen(box.modelData.key)
                }
            }
        }
    }
}
