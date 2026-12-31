import QtQuick

// A part of Diggy on a card of its own, as the blocks in Settings, with a picture
// and a heading if it has a title. It is given its size, and what lies on it fills
// what is below the heading.
Rectangle {
    id: pane

    property alias title: heading.text
    property url icon
    default property alias content: body.data
    // Where what lies on it is, for what is put back there from elsewhere.
    readonly property Item inside: body

    radius: Theme.cardRadius
    color: Theme.panel
    border.color: Theme.line
    border.width: 1

    Shadow {}

    Row {
        visible: pane.title !== ""
        x: 16
        y: 16
        height: 40
        spacing: 12

        Image {
            anchors.verticalCenter: parent.verticalCenter
            source: pane.icon
            sourceSize: Qt.size(40, 40)
        }
        Text {
            id: heading

            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(0, Math.min(implicitWidth, pane.width - 84))
            elide: Text.ElideRight
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 22
            font.bold: true
        }
    }
    Item {
        id: body

        anchors.fill: parent
        anchors.margins: 8
        anchors.topMargin: pane.title !== "" ? 68 : 8
    }
}
