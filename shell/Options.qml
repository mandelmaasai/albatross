pragma ComponentBehavior: Bound

import QtQuick

// A heading with a row of choices, of which one is chosen.
Column {
    id: options

    property alias title: heading.text
    property var choices: []
    property var value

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

                objectName: "choice-" + modelData.value
                text: modelData.label
                picture: modelData.picture ?? ""
                checked: options.value === modelData.value
                onClicked: options.chosen(modelData.value)
            }
        }
    }
}
