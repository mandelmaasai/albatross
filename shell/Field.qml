import QtQuick

// A box to type one line in.
FocusScope {
    id: field

    property alias text: input.text
    // What a test or a screen reader finds it by.
    property alias inputName: input.objectName
    property string placeholder
    // What is written can be seen but not changed.
    property alias readOnly: input.readOnly
    property bool secret: false
    property alias maximumLength: input.maximumLength

    signal accepted()

    function selectAll() {
        input.selectAll()
    }

    // Puts something where the writing is.
    function insert(added) {
        input.remove(input.selectionStart, input.selectionEnd)
        input.insert(input.cursorPosition, added)
    }

    // Takes away what is marked, or else what is before the writing place.
    function erase() {
        if (input.selectionStart !== input.selectionEnd)
            input.remove(input.selectionStart, input.selectionEnd)
        else if (input.cursorPosition > 0)
            input.remove(input.cursorPosition - 1, input.cursorPosition)
    }

    implicitWidth: 320
    implicitHeight: 48

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: Theme.panel
        border.color: input.activeFocus ? Theme.focus : Theme.edge
        border.width: input.activeFocus ? 3 : 2
    }
    Text {
        anchors.fill: input
        verticalAlignment: Text.AlignVCenter
        visible: input.text === ""
        text: field.placeholder
        elide: Text.ElideRight
        color: Theme.muted
        font: input.font
    }
    TextInput {
        id: input

        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 14
        verticalAlignment: TextInput.AlignVCenter
        focus: true
        activeFocusOnTab: true
        clip: true
        color: Theme.text
        selectionColor: Theme.selection
        selectedTextColor: Theme.text
        selectByMouse: true
        echoMode: field.secret ? TextInput.Password : TextInput.Normal
        inputMethodHints: field.secret ? Qt.ImhSensitiveData | Qt.ImhNoPredictiveText : Qt.ImhNone
        font.pixelSize: 17
        onAccepted: field.accepted()
    }
}
