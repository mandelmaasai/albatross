pragma ComponentBehavior: Bound

import QtQuick

// One button for a colour: of the letters, or behind a cell. It shows the colour
// chosen now in a bar under its sign, and a grid of colours opens below it. The
// first colour is none: the usual black letters, or nothing behind.
Rectangle {
    id: choice

    // "text" for the letters, "fill" for behind a cell.
    property string kind: "text"
    // As #rrggbb, or empty for none.
    property string value: ""
    property int highlighted: 0
    // Where the grid is put, so that it lies over the page and takes the clicks
    // that are meant for it. Without it, it is put in the button.
    property Item overlay: null
    property string tip: kind === "fill" ? "Cell colour" : "Text colour"
    readonly property bool open: list.visible
    readonly property int across: 4
    // Dark enough to read on white, and light enough to read black on.
    readonly property var options: kind === "fill" ? [
        {color: "", name: "None"},
        {color: "#fff1b8", name: "Yellow"},
        {color: "#dcede5", name: "Green"},
        {color: "#dce9f7", name: "Blue"},
        {color: "#fbe0dc", name: "Red"},
        {color: "#ece0f5", name: "Purple"},
        {color: "#fde3c8", name: "Orange"},
        {color: "#e9e9e9", name: "Grey"}
    ] : [
        {color: "", name: "Black"},
        {color: "#5e6862", name: "Grey"},
        {color: "#c23b3b", name: "Red"},
        {color: "#b35900", name: "Orange"},
        {color: "#2e7d61", name: "Green"},
        {color: "#1f5fae", name: "Blue"},
        {color: "#7a3fa0", name: "Purple"},
        {color: "#8c6a48", name: "Brown"}
    ]

    signal chosen(string color)

    function indexOfValue() {
        return Math.max(0, options.findIndex(option => option.color.toLowerCase()
                                                      === (value || "").toLowerCase()))
    }

    function show() {
        highlighted = indexOfValue()
        if (overlay) {
            const corner = choice.mapToItem(overlay, 0, choice.height + 4)
            list.x = Math.min(corner.x, overlay.width - list.width - 8)
            list.y = corner.y
        }
        list.visible = true
    }

    function pick(index) {
        list.visible = false
        chosen(options[index].color)
    }

    implicitWidth: 44
    implicitHeight: 44
    radius: 22
    color: list.visible ? Theme.hover : area.containsMouse ? Theme.hover : Theme.panel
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
        const last = options.length - 1
        if (!list.visible) {
            if (!select && event.key !== Qt.Key_Down)
                return
            choice.show()
        } else if (event.key === Qt.Key_Left) {
            highlighted = Math.max(0, highlighted - 1)
        } else if (event.key === Qt.Key_Right) {
            highlighted = Math.min(last, highlighted + 1)
        } else if (event.key === Qt.Key_Up) {
            if (highlighted < across)
                list.visible = false
            else
                highlighted -= across
        } else if (event.key === Qt.Key_Down) {
            highlighted = Math.min(last, highlighted + across)
        } else if (select) {
            choice.pick(highlighted)
        } else if (event.key === Qt.Key_Escape) {
            list.visible = false
        } else {
            return
        }
        event.accepted = true
    }

    // The sign: a letter for the letters, a bucket for behind a cell.
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 6
        visible: choice.kind !== "fill"
        text: "A"
        color: Theme.button
        font.pixelSize: 20
        font.weight: Font.DemiBold
    }
    Image {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 7
        visible: choice.kind === "fill"
        source: "images/editor/fill.svg"
        sourceSize: Qt.size(22, 22)
    }
    // The colour chosen now; for none, an outline.
    Rectangle {
        objectName: choice.objectName + "Shown"
        anchors.horizontalCenter: parent.horizontalCenter
        y: 31
        width: 22
        height: 5
        radius: 2
        color: choice.value !== "" ? choice.value : choice.kind === "fill" ? Theme.panel : Theme.text
        border.color: Theme.edge
        border.width: choice.value === "" && choice.kind === "fill" ? 1 : 0
    }

    Tip {
        text: choice.tip
        hovered: area.containsMouse && !list.visible
        visible: wanted && !list.visible
    }

    // A click does not take the keyboard from the text, so that what is chosen in
    // the text stays chosen.
    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: list.visible ? list.visible = false : choice.show()
    }

    Rectangle {
        id: list

        objectName: choice.objectName + "List"
        parent: choice.overlay ?? choice
        y: choice.height + 4
        z: 30
        width: grid.width + 24
        height: grid.height + name.height + 32
        radius: 12
        color: Theme.panel
        border.color: Theme.edge
        visible: false

        Grid {
            id: grid

            x: 12
            y: 12
            columns: choice.across
            spacing: 8

            Repeater {
                model: choice.options

                delegate: Rectangle {
                    id: swatch

                    required property int index
                    required property var modelData

                    objectName: choice.objectName + "-" + modelData.name
                    width: 44
                    height: 44
                    radius: 22
                    color: index === choice.highlighted ? Theme.accentSoft : "transparent"
                    border.color: index === choice.highlighted ? Theme.focus : "transparent"
                    border.width: 3

                    Rectangle {
                        anchors.centerIn: parent
                        width: 30
                        height: 30
                        radius: 15
                        color: swatch.modelData.color !== "" ? swatch.modelData.color
                               : choice.kind === "fill" ? Theme.panel : Theme.text
                        border.color: Theme.edge
                        border.width: 1

                        // None: a line through it.
                        Rectangle {
                            anchors.centerIn: parent
                            visible: swatch.modelData.color === "" && choice.kind === "fill"
                            width: 26
                            height: 2
                            rotation: -45
                            color: Theme.danger
                        }
                        // The colour that is chosen now.
                        Text {
                            anchors.centerIn: parent
                            visible: swatch.index === choice.indexOfValue()
                            text: "✓"
                            color: swatch.modelData.color === "" && choice.kind !== "fill"
                                   || ["#5e6862", "#c23b3b", "#b35900", "#2e7d61", "#1f5fae", "#7a3fa0", "#8c6a48"]
                                      .includes(swatch.modelData.color) ? Theme.onDark : Theme.text
                            font.pixelSize: 16
                            font.bold: true
                        }
                    }
                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onPositionChanged: choice.highlighted = swatch.index
                        onClicked: choice.pick(swatch.index)
                    }
                }
            }
        }
        // The name of the colour that the keys or the pointer are on.
        Text {
            id: name

            anchors.top: grid.bottom
            anchors.topMargin: 8
            anchors.horizontalCenter: parent.horizontalCenter
            text: choice.options[choice.highlighted]?.name ?? ""
            color: Theme.label
            font.pixelSize: 15
        }
    }
}
