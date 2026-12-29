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
    // A secret gets an eye at the end, which shows what is written and hides it again. Right
    // from the end of the text goes to it, so that it is reached with keys and a controller.
    property bool showable: false
    // What is written is shown for now; hidden again when the field is.
    property bool shown: false
    property alias eyeName: eye.objectName
    property alias maximumLength: input.maximumLength

    signal accepted()
    // Enter with Shift held, as for going back in a search.
    signal shiftAccepted()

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
    onVisibleChanged: {
        if (!visible)
            shown = false
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.fieldRadius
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
        anchors.rightMargin: eye.visible ? eye.width + 12 : 14
        verticalAlignment: TextInput.AlignVCenter
        focus: true
        activeFocusOnTab: true
        clip: true
        color: Theme.text
        selectionColor: Theme.selection
        selectedTextColor: Theme.text
        selectByMouse: true
        echoMode: field.secret && !field.shown ? TextInput.Password : TextInput.Normal
        inputMethodHints: field.secret ? Qt.ImhSensitiveData | Qt.ImhNoPredictiveText : Qt.ImhNone
        font.pixelSize: 17
        onAccepted: field.accepted()
        Keys.onReturnPressed: event => {
            if (event.modifiers & Qt.ShiftModifier)
                field.shiftAccepted()
            else
                event.accepted = false
        }
        Keys.onEnterPressed: event => {
            if (event.modifiers & Qt.ShiftModifier)
                field.shiftAccepted()
            else
                event.accepted = false
        }
        Keys.onRightPressed: event => {
            if (eye.visible && cursorPosition === text.length && selectionStart === selectionEnd)
                eye.forceActiveFocus()
            else
                event.accepted = false
        }
    }
    Rectangle {
        id: eye

        anchors.right: parent.right
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        width: 40
        height: 40
        radius: 20
        visible: field.secret && field.showable
        color: eyeArea.containsMouse ? Theme.hover : "transparent"
        border.color: Theme.focus
        border.width: activeFocus ? 3 : 0
        activeFocusOnTab: visible
        // The field comes back to the text, not to the eye, the next time it is given the keys.
        onActiveFocusChanged: {
            if (!activeFocus)
                input.focus = true
        }
        Accessible.role: Accessible.Button
        Accessible.name: field.shown ? "Hide the password" : "Show the password"

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    field.shown = !field.shown
                event.accepted = true
            } else if (event.key === Qt.Key_Left) {
                input.forceActiveFocus()
                event.accepted = true
            }
        }

        Image {
            anchors.centerIn: parent
            source: field.shown ? "images/eye-closed.svg" : "images/eye.svg"
            sourceSize: Qt.size(26, 26)
        }
        MouseArea {
            id: eyeArea

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: field.shown = !field.shown
        }
    }
}
