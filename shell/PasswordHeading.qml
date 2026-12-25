import QtQuick

// The top of a window that asks for a password: a lock on a tile of Nordic Pine, then what is
// asked for, large, and under it what the password is for. In a Sheet that is "paper".
Row {
    id: heading

    property alias title: big.text
    property alias text: small.text
    // What a test finds the words under the title by.
    property alias textName: small.objectName

    spacing: 20

    Rectangle {
        id: tile

        width: 64
        height: 64
        radius: 14
        color: Theme.pine

        Image {
            anchors.centerIn: parent
            source: "images/lock-bark.svg"
            sourceSize: Qt.size(40, 40)
        }
    }
    Column {
        width: heading.width - tile.width - heading.spacing
        anchors.verticalCenter: tile.verticalCenter
        spacing: 4

        Text {
            id: big

            width: parent.width
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            color: Theme.night
            font.pixelSize: 26
            font.weight: Font.DemiBold
        }
        Text {
            id: small

            width: parent.width
            visible: text !== ""
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            color: Theme.label
            font.pixelSize: 17
        }
    }
}
