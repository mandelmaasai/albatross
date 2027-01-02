import QtQuick

// A bar at the edge of a list that is longer than its room. It shows where in the list
// one is, and with the mouse it can be dragged, or clicked above or below the handle to
// go a page. The wheel, a finger and the keys scroll the list as before. It is put
// beside the list, as high as it.
Item {
    id: bar

    property Flickable view: null
    readonly property real ratio: view ? Math.min(1, view.visibleArea.heightRatio) : 1
    // How far the list can be scrolled.
    readonly property real travel: view ? Math.max(0, view.contentHeight - view.height) : 0

    // It was scrolled here, with the bar.
    signal moved()

    function moveTo(y) {
        view.contentY = Math.max(view.originY, Math.min(view.originY + bar.travel, y))
        moved()
    }

    width: 12
    visible: view !== null && view.visible && ratio < 0.995 && travel > 1

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: Theme.line

        MouseArea {
            anchors.fill: parent
            onClicked: mouse => {
                const page = bar.view.height * 0.9
                bar.moveTo(bar.view.contentY + (mouse.y > handle.y ? page : -page))
            }
        }
    }
    Rectangle {
        id: handle

        width: parent.width
        height: Math.max(40, bar.height * bar.ratio)
        y: bar.travel > 0 ? Math.max(0, Math.min(bar.height - height,
                (bar.view.contentY - bar.view.originY) / bar.travel * (bar.height - height))) : 0
        radius: width / 2
        color: grip.pressed || grip.containsMouse ? Theme.button : Theme.muted

        MouseArea {
            id: grip

            property real grabbed: 0

            anchors.fill: parent
            anchors.margins: -4
            hoverEnabled: true
            preventStealing: true
            onPressed: mouse => grabbed = mouse.y
            onPositionChanged: mouse => {
                if (!pressed)
                    return
                const top = handle.y + mouse.y - grabbed
                bar.moveTo(bar.view.originY + top / Math.max(1, bar.height - handle.height) * bar.travel)
            }
        }
    }
}
