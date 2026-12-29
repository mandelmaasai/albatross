pragma ComponentBehavior: Bound

import QtQuick

// A heading with a row of choices, of which one is chosen.
Column {
    id: options

    property alias title: heading.text
    property var choices: []
    property var value
    // Each choice is named this and its value, for the tests: another where the same
    // choices are on two pages.
    property string prefix: "choice-"

    signal chosen(var value)

    spacing: 10

    Text {
        id: heading

        visible: text !== ""
        color: Theme.muted
        font.pixelSize: 16
    }
    Flow {
        width: options.width
        spacing: 8

        Repeater {
            model: options.choices

            delegate: BarButton {
                required property var modelData

                objectName: options.prefix + modelData.value
                text: modelData.label
                picture: modelData.picture ?? ""
                checked: options.value === modelData.value
                onClicked: options.chosen(modelData.value)
            }
        }
    }
}
