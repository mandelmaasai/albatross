pragma ComponentBehavior: Bound

import QtQuick

// A small drop-down list, used for font and size.
Rectangle {
    id: choice

    property var options: []
    property var value
    property int highlighted: 0
    readonly property bool open: list.visible

    signal chosen(var value)

    function show() {
        highlighted = Math.max(0, options.indexOf(value))
        list.visible = true
    }

    function pick(index) {
        list.visible = false
        chosen(options[index])
    }

    implicitWidth: 90
    implicitHeight: 44
    radius: 8
    color: Theme.panel
    border.color: activeFocus ? Theme.focus : Theme.edge
    border.width: activeFocus ? 3 : 2
    activeFocusOnTab: true
    opacity: enabled ? 1 : 0.35
    z: list.visible ? 10 : 0

    onActiveFocusChanged: {
        if (!activeFocus)
            list.visible = false
    }

    Keys.onPressed: event => {
        const select = event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                     || event.key === Qt.Key_Space
        if (!list.visible) {
            if (!select && event.key !== Qt.Key_Down)
                return
            choice.show()
        } else if (event.key === Qt.Key_Up) {
            highlighted = Math.max(0, highlighted - 1)
        } else if (event.key === Qt.Key_Down) {
            highlighted = Math.min(options.length - 1, highlighted + 1)
        } else if (select) {
            choice.pick(highlighted)
        } else if (event.key === Qt.Key_Escape) {
            list.visible = false
        } else {
            return
        }
        event.accepted = true
    }

    Text {
        anchors.left: parent.left
        anchors.right: arrow.left
        anchors.leftMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        elide: Text.ElideRight
        text: choice.value ?? ""
        color: Theme.text
        font.pixelSize: 16
    }
    Text {
        id: arrow

        anchors.right: parent.right
        anchors.rightMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        text: "▾"
        color: Theme.text
        font.pixelSize: 16
    }

    MouseArea {
        anchors.fill: parent
        onClicked: list.visible ? list.visible = false : choice.show()
    }

    Rectangle {
        id: list

        y: choice.height + 4
        width: Math.max(choice.width, 120)
        height: column.height + 8
        radius: 8
        color: Theme.panel
        border.color: Theme.edge
        visible: false

        Column {
            id: column

            x: 4
            y: 4
            width: parent.width - 8

            Repeater {
                model: choice.options

                delegate: Rectangle {
                    id: option

                    required property int index
                    required property var modelData

                    width: column.width
                    height: 40
                    radius: 6
                    color: index === choice.highlighted ? Theme.accentSoft : "transparent"

                    Text {
                        x: 10
                        anchors.verticalCenter: parent.verticalCenter
                        text: option.modelData
                        color: Theme.text
                        font.pixelSize: 16
                    }
                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onPositionChanged: choice.highlighted = option.index
                        onClicked: choice.pick(option.index)
                    }
                }
            }
        }
    }
}
