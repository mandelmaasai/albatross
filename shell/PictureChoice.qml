import QtQuick

// A box with a picture and a name under it, one of several to choose from, such
// as a background or a part of the world. The chosen one has a blue edge and a
// tick in its corner.
Rectangle {
    id: box

    property alias text: label.text
    property url source
    // Filled from the picture's edges, or the whole picture shown on a plain ground.
    property bool fill: true
    property bool checked: false
    // The picture square to the left and the name beside it, for a low box.
    property bool beside: false
    // Laid over the picture, such as a camera on an empty box.
    default property alias content: picture.data

    signal clicked()

    implicitWidth: 168
    implicitHeight: 148
    radius: 10
    color: area.containsMouse ? Theme.accentSoft : Theme.panel
    border.color: activeFocus ? Theme.focus : checked ? Theme.accent : Theme.line
    border.width: activeFocus ? 4 : checked ? 3 : 2
    opacity: enabled ? 1 : 0.4
    activeFocusOnTab: true

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                box.clicked()
            event.accepted = true
        }
    }

    Rectangle {
        id: picture

        x: 8
        y: 8
        width: box.beside ? height : parent.width - 16
        height: parent.height - (box.beside ? 16 : 52)
        radius: 6
        clip: true
        color: Theme.page

        Image {
            anchors.fill: parent
            anchors.margins: box.fill ? 0 : 6
            source: box.source
            // Made once at the size it is shown in, not at the picture's own.
            sourceSize: Qt.size(width * Pixels.stage, height * Pixels.stage)
            fillMode: box.fill ? Image.PreserveAspectCrop : Image.PreserveAspectFit
            asynchronous: true
            smooth: true
        }
    }

    Text {
        id: label

        x: box.beside ? picture.width + 22 : 8
        y: box.beside ? (parent.height - height) / 2 : parent.height - height - 12
        width: box.beside ? parent.width - x - 10 : parent.width - 16
        horizontalAlignment: box.beside ? Text.AlignLeft : Text.AlignHCenter
        wrapMode: box.beside ? Text.WordWrap : Text.NoWrap
        maximumLineCount: box.beside ? 3 : 1
        elide: Text.ElideRight
        textFormat: Text.PlainText
        color: box.checked ? Theme.accent : Theme.text
        font.pixelSize: box.beside ? 15 : 16
        font.bold: box.checked
    }

    Rectangle {
        objectName: "tick"
        visible: box.checked
        x: parent.width - width - (box.beside ? 8 : 14)
        y: box.beside ? 8 : 14
        width: 28
        height: 28
        radius: 14
        color: Theme.accent
        border.color: Theme.panel
        border.width: 2

        Text {
            anchors.centerIn: parent
            text: "✓"
            color: Theme.onDark
            font.pixelSize: 16
            font.bold: true
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: box.clicked()
    }
}
