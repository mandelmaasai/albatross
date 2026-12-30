import QtQuick

// The volume in the strip over a program that plays sound: minus, the loudspeaker,
// the line with the circle, and plus. The strip is dark green, so the loudspeaker is white.
Row {
    id: control

    // It must not go away in the middle of a drag, because the sound paused.
    readonly property alias dragging: track.dragging

    spacing: 12

    // Something else may have changed it since it was last seen.
    onVisibleChanged: {
        if (visible)
            Sound.look()
    }

    ToolButton {
        objectName: "volumeQuieter"
        icon: "images/minus.svg"
        enabled: Sound.level >= 0
        onClicked: Sound.quieter()
    }
    Image {
        anchors.verticalCenter: parent.verticalCenter
        source: Sound.silent || Sound.level < 0 ? "images/muted-light.svg" : "images/volume-light.svg"
        sourceSize: Qt.size(28, 28)
        width: 28
        height: 28
    }
    VolumeTrack {
        id: track

        objectName: "volumeTrack"
    }
    ToolButton {
        objectName: "volumeLouder"
        icon: "images/plus.svg"
        enabled: Sound.level >= 0
        onClicked: Sound.louder()
    }
}
