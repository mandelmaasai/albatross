import QtQuick

// A part of a page in Settings, on a card of its own with a picture and a heading,
// as on the system card in Moleant Discover.
Rectangle {
    id: block

    property alias title: heading.text
    // Found by Settings, which lists the blocks of a page at the side.
    readonly property bool settingsBlock: true
    property url icon
    // The room there is for what lies on the card.
    readonly property real contentWidth: column.width
    default property alias content: body.data
    // What stands beside the heading, such as how something is and a link to it.
    property alias beside: besideRow.data

    // A card beside another may be made as tall as that one.
    implicitHeight: column.height + 32
    radius: Theme.cardRadius
    color: Theme.panel
    border.color: Theme.line
    border.width: 1

    Shadow {}

    Column {
        id: column

        x: 16
        y: 16
        width: parent.width - 32
        spacing: 16

        // A card without heading or picture starts with what lies on it.
        Row {
            visible: heading.text !== "" || block.icon.toString() !== ""
            spacing: 12

            // A card without a picture has the heading at the edge.
            Image {
                visible: block.icon.toString() !== ""
                source: block.icon
                sourceSize: Qt.size(48, 48)
            }
            Text {
                id: heading

                anchors.verticalCenter: parent.verticalCenter
                color: Theme.text
                font.pixelSize: 22
                font.bold: true
            }
            Row {
                id: besideRow

                anchors.verticalCenter: parent.verticalCenter
                leftPadding: 12
                spacing: 4
            }
        }
        Column {
            id: body

            width: parent.width
            spacing: 12
        }
    }
}
