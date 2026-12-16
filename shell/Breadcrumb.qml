pragma ComponentBehavior: Bound

import QtQuick

// Where one is, as steps that can be clicked. One stop for the keyboard: Left and
// Right pick a step and Enter goes there. A step also takes what is dragged onto it.
Item {
    id: crumbs

    // {name, path}, the outermost first.
    property var model: []
    property int current: model.length - 1

    signal chosen(string path)
    signal dropped(string path)

    implicitWidth: row.width
    implicitHeight: 48
    activeFocusOnTab: true
    onModelChanged: current = model.length - 1
    onActiveFocusChanged: current = model.length - 1

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Left)
            current = Math.max(0, current - 1)
        else if (event.key === Qt.Key_Right)
            current = Math.min(model.length - 1, current + 1)
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                 || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                crumbs.chosen(model[current].path)
        } else {
            return
        }
        event.accepted = true
    }

    // The folders above the ones shown.
    readonly property bool cut: row.width > width

    Text {
        objectName: "crumbsMore"
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        width: 28
        horizontalAlignment: Text.AlignHCenter
        visible: crumbs.cut
        text: "…"
        color: Theme.muted
        font.pixelSize: 22
    }
    Flickable {
        x: crumbs.cut ? 28 : 0
        width: parent.width - x
        height: parent.height
        contentWidth: row.width
        // A long path shows its end, which is where one is.
        contentX: Math.max(0, row.width - width)
        clip: true
        interactive: row.width > width

        Row {
            id: row

            height: parent.height
            spacing: 2

            Repeater {
                model: crumbs.model

                delegate: Row {
                    id: step

                    required property var modelData
                    required property int index
                    readonly property bool last: index === crumbs.model.length - 1

                    height: row.height
                    spacing: 2

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        visible: step.index > 0
                        text: "›"
                        color: Theme.muted
                        font.pixelSize: 22
                    }
                    Rectangle {
                        objectName: "crumb-" + step.modelData.name
                        anchors.verticalCenter: parent.verticalCenter
                        width: label.width + 20
                        height: 44
                        radius: 8
                        color: drop.containsDrag ? Theme.selection
                               : area.containsMouse ? Theme.hover
                                                    : "transparent"
                        border.color: Theme.focus
                        border.width: crumbs.activeFocus && crumbs.current === step.index ? 3 : 0

                        Text {
                            id: label

                            anchors.centerIn: parent
                            width: Math.min(implicitWidth, 220)
                            elide: Text.ElideMiddle
                            text: step.modelData.name
                            color: step.last ? Theme.text : Theme.label
                            font.pixelSize: 18
                            font.bold: step.last
                        }
                        DropArea {
                            id: drop

                            anchors.fill: parent
                            onDropped: crumbs.dropped(step.modelData.path)
                        }
                        MouseArea {
                            id: area

                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: crumbs.chosen(step.modelData.path)
                        }
                    }
                }
            }
        }
    }
}
