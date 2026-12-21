pragma ComponentBehavior: Bound

import QtQuick

// A small drop-down list, used for font and size.
Rectangle {
    id: choice

    property var options: []
    property var value
    property int highlighted: 0
    readonly property bool open: list.visible
    // A box to tick below the choices, such as "Numbering", or empty for none. It is
    // reached after the last choice, and ticking it does not choose anything.
    property string tickLabel: ""
    property bool ticked: false
    readonly property bool hasTick: tickLabel !== ""
    readonly property int rows: options.length + (hasTick ? 1 : 0)

    signal chosen(var value)
    signal tickToggled()

    function show() {
        highlighted = Math.max(0, options.indexOf(value))
        list.visible = true
    }

    function pick(index) {
        list.visible = false
        if (index >= options.length)
            tickToggled()
        else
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
            highlighted = Math.min(rows - 1, highlighted + 1)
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
        onClicked: {
            // Keys then go to the list.
            choice.forceActiveFocus()
            list.visible ? list.visible = false : choice.show()
        }
    }

    TextMetrics {
        id: tickSize

        text: choice.tickLabel
        font.pixelSize: 16
    }

    Rectangle {
        id: list

        y: choice.height + 4
        // Wide enough for the box to tick and its words.
        width: Math.max(choice.width, 120, choice.hasTick ? tickSize.width + 70 : 0)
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
            // The box to tick, set apart by a line.
            Rectangle {
                visible: choice.hasTick
                width: column.width
                height: 1
                color: Theme.line
            }
            Rectangle {
                id: tick

                objectName: "choiceTick"
                visible: choice.hasTick
                width: column.width
                height: 40
                radius: 6
                color: choice.highlighted === choice.options.length ? Theme.accentSoft : "transparent"

                Rectangle {
                    id: box

                    x: 10
                    anchors.verticalCenter: parent.verticalCenter
                    width: 22
                    height: 22
                    radius: 5
                    color: choice.ticked ? Theme.accent : Theme.panel
                    border.color: choice.ticked ? Theme.accent : Theme.button
                    border.width: 2

                    Text {
                        anchors.centerIn: parent
                        visible: choice.ticked
                        text: "✓"
                        color: Theme.onDark
                        font.pixelSize: 15
                        font.bold: true
                    }
                }
                Text {
                    anchors.left: box.right
                    anchors.leftMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: choice.tickLabel
                    color: Theme.text
                    font.pixelSize: 16
                }
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onPositionChanged: choice.highlighted = choice.options.length
                    onClicked: choice.pick(choice.options.length)
                }
            }
        }
    }
}
