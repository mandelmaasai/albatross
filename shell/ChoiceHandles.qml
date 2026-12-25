import QtQuick

// What is chosen with a finger: a double tap on writing chooses the word there,
// and two handles at its ends, dragged, choose more or less, as the mouse does.
// Above it is Copy, where the keyboard on the screen does not give it. They go at
// a tap elsewhere, or when nothing is chosen any more. Never in a password.
// Whoever shows them hands on the double taps (Typing.doubleTapped) and the
// presses (Typing.pressed).
Item {
    id: handles

    // The writing, while they are shown.
    property Item field: null
    // Copy above what is chosen.
    property bool copyChoice: true

    readonly property bool shown: field !== null && (field.selectedText ?? "") !== ""
    // The ends, in this item's coordinates.
    property rect startRect
    property rect endRect

    // Chooses the word at x, y in the item.
    function begin(item, x, y) {
        if (!item || (item.echoMode ?? TextInput.Normal) !== TextInput.Normal)
            return
        const at = item.positionAt(x, y)
        item.cursorPosition = at
        item.selectWord()
        field = item
        place()
    }

    function end() {
        field = null
    }

    // Where the ends are drawn now, as the field may have moved.
    function place() {
        if (!shown)
            return
        const first = field.positionToRectangle(field.selectionStart)
        const last = field.positionToRectangle(field.selectionEnd)
        const a = field.mapToItem(handles, first.x, first.y)
        const b = field.mapToItem(handles, last.x, last.y)
        startRect = Qt.rect(a.x, a.y, 1, first.height)
        endRect = Qt.rect(b.x, b.y, 1, last.height)
    }

    // Whether a point in the window is on a handle or on Copy.
    function holds(x, y) {
        if (!shown)
            return false
        for (const part of [startHandle, endHandle, copyPill]) {
            if (part.visible && part.contains(part.mapFromItem(null, x, y)))
                return true
        }
        return false
    }

    // A press beside them puts them away, once it has done what it does.
    function pressedAt(x, y) {
        if (field && !holds(x, y))
            end()
    }

    onShownChanged: {
        if (!shown)
            field = null
    }

    Connections {
        target: handles.field
        ignoreUnknownSignals: true

        function onSelectionStartChanged() { handles.place() }
        function onSelectionEndChanged() { handles.place() }
    }

    // The field may scroll or move without saying so.
    Timer {
        interval: 50
        repeat: true
        running: handles.shown
        onTriggered: handles.place()
    }

    // A drop below each end of what is chosen, pulled by its round foot.
    component Handle: Item {
        id: handle

        // The end it holds: the start or the end of what is chosen.
        property bool start: true
        property rect line: Qt.rect(0, 0, 1, 1)
        // The other end, which stays while it is dragged.
        property int fixed: 0

        readonly property real foot: 22

        visible: handles.shown
        x: line.x - width / 2
        y: line.y + line.height - 4
        width: 48
        height: foot + 26

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 0
            width: 3
            height: 10
            color: Theme.accent
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 8
            width: handle.foot
            height: handle.foot
            radius: handle.foot / 2
            color: Theme.accent
            border.color: Theme.panel
            border.width: 2
        }
        MouseArea {
            anchors.fill: parent
            preventStealing: true
            onPressed: handle.fixed = handle.start ? handles.field.selectionEnd
                                                   : handles.field.selectionStart
            onPositionChanged: mouse => {
                const field = handles.field
                if (!field)
                    return
                // The place in the writing just above the foot.
                const at = handle.mapToItem(field, mouse.x, -handle.line.height / 2)
                const to = field.positionAt(at.x, at.y)
                if (handle.start)
                    field.select(Math.min(to, handle.fixed - 1), handle.fixed)
                else
                    field.select(handle.fixed, Math.max(to, handle.fixed + 1))
            }
        }
    }

    Handle {
        id: startHandle

        objectName: "choiceStart"
        start: true
        line: handles.startRect
    }
    Handle {
        id: endHandle

        objectName: "choiceEnd"
        start: false
        line: handles.endRect
    }

    // Copy, above the start of what is chosen, inside the window.
    Rectangle {
        id: copyPill

        objectName: "choiceCopy"
        visible: handles.shown && handles.copyChoice
        x: Math.max(8, Math.min(handles.width - width - 8, handles.startRect.x - width / 2))
        y: Math.max(8, handles.startRect.y - height - 10)
        width: copyText.implicitWidth + 36
        height: 44
        radius: height / 2
        color: copyArea.pressed ? Theme.accentSoft : Theme.panel
        border.color: Theme.button
        border.width: 2

        Text {
            id: copyText

            anchors.centerIn: parent
            text: "Copy"
            color: Theme.button
            font.weight: Font.Medium
            font.pixelSize: 18
        }
        MouseArea {
            id: copyArea

            anchors.fill: parent
            onClicked: {
                Typing.copy(handles.field)
                handles.end()
            }
        }
    }
}
