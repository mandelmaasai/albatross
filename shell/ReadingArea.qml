import QtQuick

// Something longer than its room, to read: the wheel, a finger, and Up and Down (or the
// cross of a controller), Page Up, Page Down and Space move it. It has the ring of the
// keyboard, and a thin mark at the right shows where in it one is.
Flickable {
    id: area

    contentWidth: width
    clip: true
    boundsBehavior: Flickable.StopAtBounds
    activeFocusOnTab: true

    readonly property real lowest: Math.max(0, contentHeight - height)

    function moveBy(distance) {
        contentY = Math.max(0, Math.min(lowest, contentY + distance))
    }

    Keys.onPressed: event => {
        switch (event.key) {
        case Qt.Key_Up:
            if (contentY <= 0)
                return
            moveBy(-60)
            break
        case Qt.Key_Down:
            if (contentY >= lowest)
                return
            moveBy(60)
            break
        case Qt.Key_PageUp: moveBy(-height * 0.9); break
        case Qt.Key_PageDown:
        case Qt.Key_Space: moveBy(height * 0.9); break
        case Qt.Key_Home: contentY = 0; break
        case Qt.Key_End: contentY = lowest; break
        default: return
        }
        event.accepted = true
    }

    Rectangle {
        parent: area
        anchors.right: parent.right
        visible: area.lowest > 1
        y: area.lowest > 0 ? area.contentY / area.lowest * (area.height - height) : 0
        width: area.activeFocus ? 8 : 5
        height: Math.max(36, area.height * area.height / Math.max(1, area.contentHeight))
        radius: width / 2
        color: area.activeFocus ? Theme.focus : Theme.edge
    }
}
