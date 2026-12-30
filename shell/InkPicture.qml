pragma ComponentBehavior: Bound

import QtQuick

// A picture in a document in Inks, over a paragraph of its own (Document,
// inkobjects.h), so that text is above it or below it. It is chosen with a click,
// which puts a frame around it with a handle for moving it, as for a table.
FocusScope {
    id: picture

    // Its paragraph in the document.
    property int anchor: -1
    // How far from the left edge of the sheet, and how far it is being dragged
    // from its paragraph; let go of, it goes between the paragraphs there.
    property real relX: 0
    property real relY: 0
    // The widest the picture may be put, from the left edge of the sheet.
    property real room: 900
    property url source
    // The size to show it in. The shape is kept when it is made larger or smaller.
    property real pictureWidth: 100
    property real pictureHeight: 100
    property int number: 0
    // The toolbar is above the picture, unless it would not fit there.
    property bool toolsBelow: false

    // The place or the size changed, which the page must have room for.
    signal moved()
    // The place or the size was decided.
    signal edited()
    signal removeRequested()
    // To the paragraph above (-1) or below (1), or to where it was let go of.
    signal stepped(int by)
    signal dropped()

    objectName: "picture-" + number
    activeFocusOnTab: true
    width: pictureWidth
    height: pictureHeight
    onRelXChanged: moved()
    onRelYChanged: moved()
    onHeightChanged: moved()

    function snapshot() {
        return {
            anchor: anchor,
            x: relX,
            width: Math.round(pictureWidth),
            height: Math.round(pictureHeight),
            source: source.toString()
        }
    }

    function takeFocus() {
        forceActiveFocus()
    }

    function focusGrid() {
        forceActiveFocus()
    }

    function moveTo(atX, atY) {
        relX = Math.max(0, Math.min(Math.max(0, room - width), atX))
        relY = atY
    }

    // The same shape, as wide as wanted but not too small.
    function resizeTo(wide) {
        const ratio = pictureHeight / Math.max(1, pictureWidth)
        const across = Math.max(40, Math.min(room - relX, wide))
        pictureWidth = across
        pictureHeight = across * ratio
    }

    Keys.onPressed: event => {
        const step = event.modifiers & Qt.ShiftModifier ? 48 : 12
        if (event.key === Qt.Key_Left)
            moveTo(relX - step, relY)
        else if (event.key === Qt.Key_Right)
            moveTo(relX + step, relY)
        else if (event.key === Qt.Key_Up || event.key === Qt.Key_Down) {
            stepped(event.key === Qt.Key_Up ? -1 : 1)
            event.accepted = true
            return
        } else if (event.key === Qt.Key_Delete || event.key === Qt.Key_Backspace) {
            if (!event.isAutoRepeat)
                removeRequested()
            event.accepted = true
            return
        } else
            return
        edited()
        event.accepted = true
    }

    Image {
        id: shown

        objectName: "pictureImage-" + picture.number
        anchors.fill: parent
        source: picture.source
        fillMode: Image.Stretch
        smooth: true
        asynchronous: false

        // A click chooses it.
        TapHandler {
            onTapped: picture.forceActiveFocus()
        }
    }

    // The picture can also be dragged by itself once it is chosen, but not by the
    // edge, where the corner is.
    Item {
        anchors.fill: parent
        anchors.margins: 20

        DragHandler {
            property real fromX
            property real fromY

            target: null
            enabled: picture.activeFocus
            onActiveChanged: {
                if (active) {
                    fromX = picture.relX
                    fromY = picture.relY
                } else {
                    picture.dropped()
                    picture.edited()
                }
            }
            onTranslationChanged: {
                if (active)
                    picture.moveTo(fromX + translation.x, fromY + translation.y)
            }
        }
    }

    // The frame, shown when the picture is chosen.
    Rectangle {
        anchors.fill: parent
        anchors.margins: -2
        visible: picture.activeFocus
        color: "transparent"
        border.color: Theme.focus
        border.width: 3
    }

    // The corner that is dragged to make it larger or smaller.
    Rectangle {
        objectName: "pictureCorner-" + picture.number
        x: picture.width - width / 2 - 2
        y: picture.height - height / 2 - 2
        width: 26
        height: 26
        radius: 13
        visible: picture.activeFocus
        color: Theme.panel
        border.color: Theme.focus
        border.width: 3
        z: 3

        Rectangle {
            anchors.centerIn: parent
            width: 8
            height: 8
            radius: 1
            color: Theme.focus
        }
        HoverHandler {
            cursorShape: Qt.SizeFDiagCursor
        }
        DragHandler {
            property real from

            target: null
            onActiveChanged: {
                if (active)
                    from = picture.pictureWidth
                else
                    picture.edited()
            }
            onTranslationChanged: {
                if (active)
                    picture.resizeTo(from + translation.x)
            }
        }
    }

    Row {
        id: tools

        // Beside the picture where the page has room for them, so that they cover no
        // text; otherwise above it, or below it at the top of what is seen.
        readonly property bool beside: picture.relX + picture.width + 20 + width <= picture.room + 40
        visible: picture.activeFocus
        x: beside ? picture.width + 20 : 0
        y: beside ? 0 : picture.toolsBelow ? picture.height + 12 : -tools.height - 10
        spacing: 2
        z: 2

        ToolButton {
            objectName: "pictureMove-" + picture.number
            icon: "images/editor/move.svg"

            handle: true
            ground: picture.parent
            property real fromX
            property real fromY
            onDragStarted: {
                fromX = picture.relX
                fromY = picture.relY
            }
            onDragged: (across, down) => picture.moveTo(fromX + across, fromY + down)
            onDragEnded: {
                picture.dropped()
                picture.edited()
            }
        }
        ToolButton {
            objectName: "pictureRemove-" + picture.number
            icon: "images/editor/close.svg"
            onClicked: picture.removeRequested()
        }
    }
}
