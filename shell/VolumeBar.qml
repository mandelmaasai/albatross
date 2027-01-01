import QtQuick

// The volume, shown for a moment when it is changed.
Rectangle {
    id: bar

    property int level: 0
    property bool muted: false

    objectName: "volumeBar"
    width: 280
    height: 56
    radius: 28
    color: Theme.glass("#f2ffffff")
    border.color: Theme.edge
    visible: opacity > 0
    opacity: hide.running ? 1 : 0
    Behavior on opacity { NumberAnimation { duration: Theme.ms(150) } }

    Connections {
        target: Sound

        function onChanged(level, muted) {
            bar.level = level
            bar.muted = muted
            hide.restart()
        }
    }

    Timer {
        id: hide

        interval: 1500
    }

    Image {
        x: 16
        anchors.verticalCenter: parent.verticalCenter
        source: bar.muted || bar.level <= 0 ? "images/muted.svg" : "images/volume.svg"
        sourceSize: Qt.size(30, 30)
    }

    Rectangle {
        id: track

        x: 60
        anchors.verticalCenter: parent.verticalCenter
        width: 146
        height: 8
        radius: 4
        color: Theme.line
        visible: bar.level >= 0

        Rectangle {
            width: parent.width * Math.min(100, Math.max(0, bar.level)) / 100
            height: parent.height
            radius: 4
            color: bar.muted ? Theme.edge : Theme.button
        }
    }

    Text {
        objectName: "volumeText"
        anchors.right: parent.right
        anchors.rightMargin: 18
        anchors.verticalCenter: parent.verticalCenter
        text: bar.level < 0 ? "No sound device" : bar.muted ? "Off" : bar.level + "%"
        color: Theme.text
        font.pixelSize: 17
        font.bold: true
    }
}
