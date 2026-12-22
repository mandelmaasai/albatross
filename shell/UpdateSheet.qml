import QtQuick

// Asks for the password before the updates are installed, and says what is going to
// be installed. It stays open until the work has begun, so that a wrong password is
// told here and can be typed again; then the work goes on in About.
Sheet {
    id: sheet

    // What is installed, as UpdateSettings lists it: name and description.
    property var rows: []
    // The password was given, and the answer is awaited.
    property bool waiting: false
    property string problem: ""

    // The window was closed, however that happened.
    signal closed()

    function begin(list) {
        rows = list
        password.text = ""
        problem = ""
        waiting = false
        visible = true
        password.forceActiveFocus()
    }

    function close() {
        visible = false
        waiting = false
        closed()
    }

    function install() {
        if (password.text === "" || waiting)
            return
        problem = ""
        waiting = true
        Updater.install(password.text)
        password.text = ""
    }

    objectName: "updateSheet"
    title: "Install updates"
    panelWidth: 560
    panelHeight: 330 + rows.length * 34
    // Once it has started it cannot be taken back here.
    onDismissed: {
        if (!waiting)
            close()
    }

    Connections {
        target: Updater
        enabled: sheet.waiting

        function onChanged() {
            if (Updater.begun || Updater.state === "installed") {
                sheet.close()
            } else if (Updater.state !== "installing") {
                // A wrong password, or nothing came of it.
                sheet.waiting = false
                sheet.problem = Updater.problem
                password.forceActiveFocus()
            }
        }
    }

    Column {
        width: parent.width
        spacing: 12

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: sheet.rows.length === 1 ? "This is installed:" : "These are installed:"
            color: Theme.label
            font.pixelSize: 16
        }
        Repeater {
            model: sheet.rows

            delegate: Text {
                required property var modelData

                objectName: "installing-" + modelData.key
                width: parent.width
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: "•  " + modelData.name
                color: Theme.text
                font.pixelSize: 18
                font.weight: Font.Medium
            }
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Type your password to begin. You can go on using the computer meanwhile."
            color: Theme.label
            font.pixelSize: 16
        }
        Field {
            id: password

            inputName: "updatePassword"
            width: parent.width
            secret: true
            readOnly: sheet.waiting
            placeholder: "Your password"
            onAccepted: sheet.install()
            KeyNavigation.down: ok
        }
        Text {
            objectName: "updateSheetProblem"
            width: parent.width
            wrapMode: Text.Wrap
            visible: text !== ""
            textFormat: Text.PlainText
            text: sheet.waiting ? "Checking the password…" : sheet.problem
            color: sheet.waiting ? Theme.muted : Theme.danger
            font.pixelSize: 15
        }
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancel

            objectName: "cancelUpdate"
            enabled: !sheet.waiting
            text: "Cancel"
            KeyNavigation.right: ok
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.close()
        }
        BarButton {
            id: ok

            objectName: "confirmUpdate"
            enabled: !sheet.waiting
            primary: true
            text: "Install"
            KeyNavigation.left: cancel
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.install()
        }
    }
}
