pragma ComponentBehavior: Bound

import QtQuick

// One button for how the text is placed. It shows the way it is placed now, and a
// list with the four ways opens below it.
Rectangle {
    id: choice

    // Qt.AlignLeft, AlignHCenter, AlignRight or AlignJustify.
    property int value: Qt.AlignLeft
    property int highlighted: 0
    // Where the list is put, so that it lies over the page and takes the clicks
    // that are meant for it. Without it, it is put in the button.
    property Item overlay: null
    readonly property bool open: list.visible
    readonly property var options: [
        {alignment: Qt.AlignLeft, name: "Left", icon: "images/editor/align-left.svg"},
        {alignment: Qt.AlignHCenter, name: "Middle", icon: "images/editor/align-center.svg"},
        {alignment: Qt.AlignRight, name: "Right", icon: "images/editor/align-right.svg"},
        {alignment: Qt.AlignJustify, name: "Both sides", icon: "images/editor/align-justify.svg"}
    ]

    signal chosen(int alignment)

    function indexOfValue() {
        return Math.max(0, options.findIndex(option => option.alignment === value))
    }

    function show() {
        highlighted = indexOfValue()
        if (overlay) {
            const corner = choice.mapToItem(overlay, 0, choice.height + 4)
            list.x = corner.x
            list.y = corner.y
        }
        list.visible = true
    }

    function pick(index) {
        list.visible = false
        chosen(options[index].alignment)
    }

    implicitWidth: 66
    implicitHeight: 44
    radius: 22
    color: list.visible ? Theme.hover : Theme.panel
    border.color: activeFocus ? Theme.focus : Theme.edge
    border.width: activeFocus ? 4 : 2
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

    Image {
        objectName: "alignShown"
        x: 11
        anchors.verticalCenter: parent.verticalCenter
        source: choice.options[choice.indexOfValue()].icon
        sourceSize: Qt.size(24, 24)
    }
    Text {
        anchors.right: parent.right
        anchors.rightMargin: 11
        anchors.verticalCenter: parent.verticalCenter
        text: "▾"
        color: Theme.text
        font.pixelSize: 16
    }

    // A click does not take the keyboard from the text, so that what is chosen in
    // the text stays chosen.
    MouseArea {
        id: area

        anchors.fill: parent
        onClicked: {
            list.visible ? list.visible = false : choice.show()
        }
    }

    Rectangle {
        id: list

        parent: choice.overlay ?? choice
        y: choice.height + 4
        z: 30
        width: 150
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

                    objectName: "align-" + modelData.name
                    width: column.width
                    height: 40
                    radius: 6
                    color: index === choice.highlighted ? Theme.accentSoft : "transparent"

                    Image {
                        x: 8
                        anchors.verticalCenter: parent.verticalCenter
                        source: option.modelData.icon
                        sourceSize: Qt.size(24, 24)
                    }
                    Text {
                        x: 44
                        anchors.verticalCenter: parent.verticalCenter
                        text: option.modelData.name
                        color: Theme.text
                        font.pixelSize: 16
                        font.bold: option.modelData.alignment === choice.value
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
