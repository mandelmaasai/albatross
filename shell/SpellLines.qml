import QtQuick

// A red wavy line under each misspelt word in a text field of Albatross's own, as in
// Emails and Cells (Spelling.misspeltIn), drawn over the text, as Qt Quick before 6.12
// draws no wavy or coloured underline. Put it inside the TextEdit or TextInput, which
// it fills. A word being written is marked only once the cursor has left it. Inks has
// its own (Editor.qml), as its text is a document.
Item {
    id: lines

    // The TextEdit or TextInput it is in.
    required property Item field
    // The part that is seen, from top to bottom in the field's own coordinates.
    property real viewTop: 0
    property real viewBottom: field.height
    // The misspelt words that are drawn, each {start, end}.
    property var marks: []
    // Where somebody is writing a word; -1 when nobody is.
    property int writingAt: -1
    // The text as it was, to see where it changed.
    property string before: ""

    function refresh() {
        if (!Spelling.active || !field.visible) {
            if (marks.length > 0)
                marks = []
            return
        }
        const from = field.positionAt(0, Math.max(0, viewTop))
        const to = field.positionAt(field.width, viewBottom)
        marks = Spelling.misspeltIn(field.text, from, to, writingAt)
    }

    // The text was put there rather than written, so every word in it is marked.
    function settle() {
        before = field.text
        writingAt = -1
        later.restart()
    }

    function noteWriting() {
        const text = field.text
        const at = field.cursorPosition
        const edited = Spelling.editedAround(before, text, at)
        if (text === before)
            return
        before = text
        writingAt = edited && field.activeFocus && field.selectionStart === field.selectionEnd ? at : -1
        later.restart()
    }

    anchors.fill: parent

    Component.onCompleted: settle()

    Timer {
        id: later

        interval: 150
        onTriggered: lines.refresh()
    }

    Connections {
        target: Spelling

        function onChanged() {
            later.restart()
        }
    }
    Connections {
        target: lines.field

        function onTextChanged() {
            later.restart()
            Qt.callLater(lines.noteWriting)
        }
        // The word that was being written is marked once the cursor has left it.
        function onCursorPositionChanged() {
            const at = lines.field.cursorPosition
            const text = lines.field.text
            if (lines.writingAt >= 0 && !Spelling.inOneWord(text.substring(Math.min(at, lines.writingAt),
                                                                         Math.max(at, lines.writingAt)))) {
                lines.writingAt = -1
                later.restart()
            }
        }
        function onWidthChanged() {
            later.restart()
        }
        function onVisibleChanged() {
            later.restart()
        }
    }
    onViewTopChanged: later.restart()
    onViewBottomChanged: later.restart()

    Repeater {
        model: lines.marks

        delegate: Image {
            required property var modelData

            readonly property rect from: lines.field.positionToRectangle(modelData.start)
            readonly property rect to: lines.field.positionToRectangle(modelData.end)

            objectName: "spellLine-" + modelData.start
            // A word does not break over two lines; if it seems to, it is not drawn.
            visible: to.y === from.y && to.x > from.x
            x: from.x
            y: from.y + from.height - 2
            width: to.x - from.x
            height: 4
            source: "images/spell-wave.svg"
            sourceSize: Qt.size(6, 4)
            fillMode: Image.Tile
            horizontalAlignment: Image.AlignLeft
        }
    }
}
