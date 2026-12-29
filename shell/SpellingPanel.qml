import QtQuick

// Spelling in Inks, under the gear, in the column at the left as Search is: the
// misspelt word at hand, what it may have been meant to be, and Add to dictionary,
// Ignore and Next. Whoever holds it does the work (Editor.qml). A short press on
// Esc closes it there.
FocusScope {
    id: panel

    // The word at hand, or "" when nothing is misspelt.
    property string word: ""
    property var suggestions: []

    signal replaced(string text)
    signal added()
    signal ignored()
    signal skipped()
    signal closeRequested()

    // The keys on the first suggestion, or else on what there is to press.
    function start() {
        Qt.callLater(() => (choices.count > 0 ? choices.itemAt(0)
                            : word !== "" ? add : close).forceActiveFocus())
    }

    objectName: "spellingPanel"

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: Theme.panel
        border.color: Theme.line
    }

    Text {
        id: title

        x: 18
        y: 14
        text: "Spelling"
        color: Theme.label
        font.pixelSize: 13
        font.bold: true
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 1.2
    }
    Rectangle {
        id: line

        anchors.top: title.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        anchors.topMargin: 10
        height: 1
        color: Theme.line
    }

    Column {
        anchors.top: line.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        anchors.topMargin: 14
        spacing: 12

        Text {
            objectName: "spellingWord"
            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            text: panel.word !== "" ? panel.word : "No misspelt words."
            color: panel.word !== "" ? Theme.text : Theme.muted
            font.pixelSize: panel.word !== "" ? 22 : 16
            font.bold: panel.word !== ""
        }
        Text {
            visible: panel.word !== "" && panel.suggestions.length === 0
            width: parent.width
            wrapMode: Text.Wrap
            text: "No suggestions."
            color: Theme.muted
            font.pixelSize: 15
        }
        Flow {
            width: parent.width
            spacing: 8

            Repeater {
                id: choices

                model: panel.suggestions

                delegate: BarButton {
                    required property string modelData
                    required property int index

                    objectName: "suggestion-" + modelData
                    width: Math.min(implicitWidth, parent.width)
                    text: modelData
                    KeyNavigation.up: index > 0 ? choices.itemAt(index - 1) : null
                    KeyNavigation.down: index + 1 < choices.count ? choices.itemAt(index + 1) : add
                    onClicked: panel.replaced(modelData)
                }
            }
        }
        Flow {
            width: parent.width
            spacing: 8
            visible: panel.word !== ""

            BarButton {
                id: add

                objectName: "spellingAdd"
                text: "Add to dictionary"
                KeyNavigation.up: choices.count > 0 ? choices.itemAt(choices.count - 1) : null
                KeyNavigation.down: ignore
                onClicked: panel.added()
            }
            BarButton {
                id: ignore

                objectName: "spellingIgnore"
                text: "Ignore"
                KeyNavigation.up: add
                KeyNavigation.right: skip
                KeyNavigation.down: close
                onClicked: panel.ignored()
            }
            BarButton {
                id: skip

                objectName: "spellingNext"
                text: "Next"
                KeyNavigation.up: add
                KeyNavigation.left: ignore
                KeyNavigation.down: close
                onClicked: panel.skipped()
            }
        }
    }

    // For a finger and the controller, which have no Esc to press briefly.
    BarButton {
        id: close

        objectName: "spellingClose"
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        text: "Close"
        KeyNavigation.up: panel.word !== "" ? ignore : null
        onClicked: panel.closeRequested()
    }
}
