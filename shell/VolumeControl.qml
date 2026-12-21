import QtQuick

// The volume in the strip over a program that plays sound: minus, the line with
// the circle, and plus.
Row {
    id: control

    // It must not go away in the middle of a drag, because the sound paused.
    readonly property alias dragging: track.dragging

    spacing: 16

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
