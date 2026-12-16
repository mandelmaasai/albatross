import QtQuick

// The heading of a column in a list. Choosing it sorts by that column, and
// choosing it again turns the order around.
FocusScope {
    id: header

    property string text
    // What the list is sorted by, and whether the order is turned around.
    property string key
    property string sortedBy
    property bool turned: false
    readonly property bool sorted: sortedBy === key
    property alias contentAlignment: label.horizontalAlignment

    signal chosen()

    implicitHeight: 34
    activeFocusOnTab: true

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
            || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                header.chosen()
            event.accepted = true
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: header.activeFocus ? Theme.accentSoft : "transparent"
        border.color: header.activeFocus ? Theme.focus : "transparent"
        border.width: header.activeFocus ? 3 : 0
    }
    Text {
        id: label

        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        text: header.text + (header.sorted ? (header.turned ? "  ▼" : "  ▲") : "")
        color: header.sorted ? Theme.accent : Theme.muted
        font.pixelSize: 14
        font.bold: header.sorted
    }
    MouseArea {
        anchors.fill: parent
        onClicked: {
            header.forceActiveFocus()
            header.chosen()
        }
    }
}
