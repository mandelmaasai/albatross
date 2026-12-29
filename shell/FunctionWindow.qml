pragma ComponentBehavior: Bound

import QtQuick
import "functions.js" as Functions

// The window behind the fx button: first the functions, then what the chosen one
// needs. Everything is large enough for a finger.
Sheet {
    id: window

    property var chosen: null
    property var values: ({})
    // The numbers above the cell, offered where they are likely to be wanted.
    property string above: ""
    readonly property string formula: chosen ? Functions.build(chosen, values) : ""

    signal inserted(string formula)
    signal pickRequested(string key)

    objectName: "functionWindow"
    title: chosen ? chosen.name + ": " + chosen.help.toLowerCase() : "Functions"
    panelWidth: 760
    panelHeight: 600
    closable: true
    closeBelow: true
    closeName: "functionClose"

    // Esc closes at once, wherever the keyboard is. There is nothing to hold.
    Shortcut {
        sequences: ["Escape"]
        enabled: window.visible
        autoRepeat: false
        onActivated: window.dismissed()
    }

    // Opens the list of functions. For a cell that already has a function built
    // here, the window opens on it instead, so that it can be changed.
    function start(likely, current) {
        above = likely
        chosen = null
        values = {}
        visible = true
        const found = current ? Functions.parse(current) : null
        if (found) {
            values = found.values
            chosen = found.entry
            insert.forceActiveFocus()
            return
        }
        tiles.itemAt(0).forceActiveFocus()
    }

    function choose(entry) {
        if (entry.fields.length === 0) {
            inserted("=" + entry.name + "()")
            return
        }
        values = Functions.start(entry, above)
        chosen = entry
        // A function of cells goes straight to marking them in the spreadsheet,
        // with the numbers above marked already when they are the likely ones.
        if (entry.fields[0].type === "range") {
            pickRequested(entry.fields[0].key)
            return
        }
        formula !== "" ? insert.forceActiveFocus() : back.forceActiveFocus()
    }

    // Back from marking cells. Without cells the field is left as it was. A
    // function that needs nothing but those cells is put in at once.
    function resume(key, cells) {
        if (cells !== "")
            set(key, cells)
        if (cells !== "" && chosen && chosen.fields.length === 1 && formula !== "") {
            inserted(formula)
            return
        }
        visible = true
        insert.enabled ? insert.forceActiveFocus() : back.forceActiveFocus()
    }

    function set(key, value) {
        values = Object.assign({}, values, { [key]: value })
    }

    // A text field, with a button for marking cells instead of typing.
    component InputRow: Row {
        id: input

        property string key
        property string label

        width: parent.width
        height: 48
        spacing: 10

        Text {
            width: 180
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            text: input.label
            color: Theme.text
            font.pixelSize: 17
        }
        Rectangle {
            width: input.width - 180 - 120 - 2 * input.spacing
            height: 48
            radius: 8
            color: Theme.panel
            border.color: field.activeFocus ? Theme.focus : Theme.edge
            border.width: field.activeFocus ? 3 : 2

            TextInput {
                id: field

                objectName: "field-" + input.key
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                verticalAlignment: TextInput.AlignVCenter
                clip: true
                color: Theme.text
                selectByMouse: true
                font.pixelSize: 17
                activeFocusOnTab: true
                text: window.values[input.key] ?? ""
                onTextEdited: window.set(input.key, text)
                onAccepted: {
                    if (window.formula !== "")
                        window.inserted(window.formula)
                }
            }
        }
        BarButton {
            objectName: "pick-" + input.key
            implicitWidth: 120
            text: "Select…"
            onClicked: window.pickRequested(input.key)
        }
    }

    // Buttons to choose one of a few things.
    component ChoiceRow: Row {
        id: choice

        property string key
        property string label
        property string fallback
        property var choices: []

        width: parent.width
        height: 48
        spacing: 10

        Text {
            width: 180
            anchors.verticalCenter: parent.verticalCenter
            text: choice.label
            color: Theme.text
            font.pixelSize: 17
        }
        Repeater {
            model: choice.choices

            delegate: BarButton {
                required property var modelData

                objectName: "choose-" + choice.key + "-" + modelData.value
                implicitWidth: Math.max(64, modelData.label.length * 11 + 28)
                text: modelData.label
                checked: (window.values[choice.key] ?? choice.fallback) === modelData.value
                onClicked: window.set(choice.key, modelData.value)
            }
        }
    }

    readonly property var comparisons: [
        { label: "=", value: "=" }, { label: "≠", value: "<>" }, { label: "<", value: "<" },
        { label: ">", value: ">" }, { label: "≤", value: "<=" }, { label: "≥", value: ">=" }
    ]

    // The functions, four in a row.
    Flickable {
        anchors.fill: parent
        visible: window.chosen === null
        contentHeight: grid.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Grid {
            id: grid

            width: parent.width
            columns: 4
            spacing: 8

            Repeater {
                id: tiles

                model: Functions.list

                delegate: Rectangle {
                    id: tile

                    required property var modelData
                    required property int index

                    function go(to) {
                        if (to >= 0 && to < tiles.count)
                            tiles.itemAt(to).forceActiveFocus()
                    }

                    objectName: "fn-" + modelData.name
                    width: (grid.width - 3 * grid.spacing) / 4
                    height: 80
                    radius: 12
                    color: area.containsMouse ? Theme.hover : Theme.panel
                    border.color: activeFocus ? Theme.focus : Theme.edge
                    border.width: activeFocus ? 3 : 2
                    activeFocusOnTab: true

                    Keys.onLeftPressed: go(index - 1)
                    Keys.onRightPressed: go(index + 1)
                    Keys.onUpPressed: go(index - grid.columns)
                    Keys.onDownPressed: go(index + grid.columns)
                    Keys.onReturnPressed: window.choose(modelData)
                    Keys.onEnterPressed: window.choose(modelData)
                    Keys.onSpacePressed: window.choose(modelData)

                    Column {
                        anchors.centerIn: parent
                        width: parent.width - 12
                        spacing: 4

                        Text {
                            width: parent.width
                            horizontalAlignment: Text.AlignHCenter
                            text: tile.modelData.name
                            color: Theme.text
                            font.pixelSize: 18
                            font.bold: true
                        }
                        Text {
                            width: parent.width
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            text: tile.modelData.help
                            color: Theme.muted
                            font.pixelSize: 13
                        }
                    }
                    MouseArea {
                        id: area

                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: window.choose(tile.modelData)
                    }
                }
            }
        }
    }

    // What the chosen function needs.
    Item {
        anchors.fill: parent
        visible: window.chosen !== null

        Flickable {
            anchors.fill: parent
            anchors.bottomMargin: 60
            contentHeight: form.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: form

                width: parent.width
                spacing: 10

                Repeater {
                    model: window.chosen ? window.chosen.fields : []

                    delegate: Column {
                        id: entry

                        required property var modelData
                        readonly property bool condition: modelData.type === "condition"
                        readonly property bool criteria: modelData.type === "criteria"

                        width: form.width
                        spacing: 10

                        InputRow {
                            visible: entry.condition
                            key: entry.modelData.key + "Left"
                            label: entry.modelData.label
                        }
                        ChoiceRow {
                            visible: entry.condition || entry.criteria
                            key: entry.modelData.key + "Op"
                            label: entry.criteria ? entry.modelData.label : ""
                            fallback: "="
                            choices: window.comparisons
                        }
                        InputRow {
                            visible: entry.condition || entry.criteria
                            key: entry.modelData.key + "Right"
                            label: entry.condition ? "Compared with" : "Value"
                        }
                        InputRow {
                            visible: entry.modelData.type === "range" || entry.modelData.type === "value"
                            key: entry.modelData.key
                            label: entry.modelData.label + (entry.modelData.optional ? " (if wanted)" : "")
                        }
                        ChoiceRow {
                            visible: entry.modelData.type === "match"
                            key: entry.modelData.key
                            label: entry.modelData.label
                            fallback: "exact"
                            choices: [{ label: "Exact", value: "exact" }, { label: "Closest", value: "about" }]
                        }
                        // Counting up and down, so that nothing has to be typed.
                        Row {
                            visible: entry.modelData.type === "number"
                            height: 48
                            spacing: 10

                            Text {
                                width: 180
                                anchors.verticalCenter: parent.verticalCenter
                                text: entry.modelData.label
                                color: Theme.text
                                font.pixelSize: 17
                            }
                            BarButton {
                                objectName: "less-" + entry.modelData.key
                                implicitWidth: 56
                                text: "−"
                                onClicked: window.set(entry.modelData.key,
                                        Math.max(0, window.values[entry.modelData.key] - 1))
                            }
                            Text {
                                width: 44
                                anchors.verticalCenter: parent.verticalCenter
                                horizontalAlignment: Text.AlignHCenter
                                text: window.values[entry.modelData.key] ?? ""
                                color: Theme.text
                                font.pixelSize: 19
                            }
                            BarButton {
                                objectName: "more-" + entry.modelData.key
                                implicitWidth: 56
                                text: "+"
                                onClicked: window.set(entry.modelData.key, window.values[entry.modelData.key] + 1)
                            }
                        }
                    }
                }
            }
        }

        Text {
            anchors.left: parent.left
            anchors.right: actions.left
            anchors.rightMargin: 12
            anchors.verticalCenter: actions.verticalCenter
            elide: Text.ElideMiddle
            objectName: "formulaPreview"
            text: window.formula
            color: Theme.muted
            font.pixelSize: 16
        }
        Row {
            id: actions

            anchors.right: parent.right
            anchors.bottom: parent.bottom
            spacing: 8

            BarButton {
                id: back

                objectName: "fnBack"
                text: "Back"
                onClicked: window.start(window.above)
            }
            BarButton {
                id: insert

                objectName: "fnInsert"
                text: "Insert"
                enabled: window.formula !== ""
                onClicked: window.inserted(window.formula)
            }
        }
    }
}
