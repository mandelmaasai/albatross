import QtQuick

// Search in Inks and Cells, in the column at the left: a field, how many are found,
// and Previous and Next. Whoever holds it does the searching (Editor.qml, Cells.qml).
// Enter is Next, Shift+Enter Previous; a short press on Esc closes it there.
FocusScope {
    id: panel

    // How many are found, and which of them is at hand, from 0; -1 for none.
    property int count: 0
    property int current: -1
    property alias text: field.text

    // The text to look for changed.
    signal searched(string text)
    // To the next match (1) or the one before (-1).
    signal stepped(int by)
    signal closeRequested()

    // Opens with the keys in the field, what was written before chosen.
    function start() {
        field.forceActiveFocus()
        field.selectAll()
    }

    objectName: "searchPanel"

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: Theme.panel
        border.color: Theme.line
    }

    // As the table of contents, whose place it takes in Inks.
    Text {
        id: title

        x: 18
        y: 14
        text: "Search"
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

    Field {
        id: field

        inputName: "searchField"
        anchors.top: line.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        placeholder: "Search"
        onTextChanged: panel.searched(text)
        onAccepted: panel.stepped(1)
        onShiftAccepted: panel.stepped(-1)
        KeyNavigation.tab: previous
        KeyNavigation.down: previous
    }

    Text {
        id: tally

        objectName: "searchCount"
        anchors.top: field.bottom
        anchors.topMargin: 10
        anchors.left: parent.left
        anchors.leftMargin: 18
        text: field.text === "" ? "" : panel.count === 0 ? "Not found"
              : panel.current >= 0 ? (panel.current + 1) + " of " + panel.count : panel.count + " found"
        color: Theme.muted
        font.pixelSize: 16
    }

    Flow {
        id: steps

        anchors.top: tally.bottom
        anchors.topMargin: 10
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        spacing: 8

        BarButton {
            id: previous

            objectName: "searchPrevious"
            text: "Previous"
            enabled: panel.count > 0
            KeyNavigation.tab: next
            KeyNavigation.backtab: field
            KeyNavigation.right: next
            KeyNavigation.up: field
            KeyNavigation.down: close
            onClicked: panel.stepped(-1)
        }
        BarButton {
            id: next

            objectName: "searchNext"
            text: "Next"
            enabled: panel.count > 0
            KeyNavigation.tab: close
            KeyNavigation.backtab: previous
            KeyNavigation.left: previous
            KeyNavigation.up: field
            KeyNavigation.down: close
            onClicked: panel.stepped(1)
        }
    }

    // For a finger and the controller, which have no Esc to press briefly.
    BarButton {
        id: close

        objectName: "searchClose"
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        text: "Close"
        KeyNavigation.backtab: next
        KeyNavigation.up: next
        onClicked: panel.closeRequested()
    }
}
