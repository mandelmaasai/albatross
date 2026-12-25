import QtQuick

// Asks what there is to do, before it is put on deck.
Sheet {
    id: sheet

    // What a test finds the field by, where there is more than one.
    property alias inputName: input.objectName

    signal accepted(string text)
    signal cancelled()

    title: "Add to On Deck"
    panelHeight: 200
    onDismissed: cancel()

    // Shows the dialog with a suggestion, which typing replaces.
    function ask(suggestion) {
        visible = true
        input.text = suggestion
        input.forceActiveFocus()
        input.selectAll()
    }

    function finish() {
        const text = input.text.trim()
        if (text === "")
            return
        visible = false
        accepted(text)
    }

    function cancel() {
        visible = false
        cancelled()
    }

    Column {
        anchors.fill: parent
        spacing: 16

        Rectangle {
            width: parent.width
            height: 48
            radius: 8
            color: Theme.panel
            border.color: input.activeFocus ? Theme.focus : Theme.edge
            border.width: input.activeFocus ? 3 : 2

            TextInput {
                id: input

                objectName: "deckInput"
                anchors.fill: parent
                anchors.margins: 12
                verticalAlignment: TextInput.AlignVCenter
                clip: true
                color: Theme.text
                selectionColor: Theme.selection
                selectByMouse: true
                font.pixelSize: 18
                KeyNavigation.tab: cancelButton
                KeyNavigation.backtab: addButton
                onAccepted: sheet.finish()
            }
        }
        Row {
            anchors.right: parent.right
            spacing: 8

            BarButton {
                id: cancelButton

                objectName: "deckCancel"
                text: "Cancel"
                KeyNavigation.tab: addButton
                KeyNavigation.backtab: input
                onClicked: sheet.cancel()
            }
            BarButton {
                id: addButton

                objectName: "deckConfirm"
                text: "Add"
                KeyNavigation.tab: input
                KeyNavigation.backtab: cancelButton
                onClicked: sheet.finish()
            }
        }
    }
}
