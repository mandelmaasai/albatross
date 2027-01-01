import QtQuick

// Makes what it is put in come softly when it is shown: a fade, and a little
// growing from the middle. It takes about a quarter of a second and nothing
// waits for it, so keys and clicks go to the window the whole time. It does
// nothing while the window is hidden, so it costs nothing then.
Item {
    id: appearing

    readonly property Item target: parent

    visible: false

    Connections {
        target: appearing.target

        function onVisibleChanged() {
            if (appearing.target.visible)
                animation.restart()
        }
    }

    ParallelAnimation {
        id: animation

        NumberAnimation {
            target: appearing.target
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.ms(240)
            easing.type: Easing.OutQuad
        }
        NumberAnimation {
            target: appearing.target
            property: "scale"
            from: 0.97
            to: 1
            duration: Theme.ms(300)
            easing.type: Easing.OutCubic
        }
    }
}
