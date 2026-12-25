import QtQuick

// The last step of a change to the firewall: the owner's password, which the firewall's
// program checks. It says what is going to be done, and stays open until it is done, so that
// a wrong password is told here and can be typed again. Turning the firewall on needs none.
Sheet {
    id: sheet

    // What is going to be done, as "Incoming: let in SSH, TCP 22, from the home network".
    property string what: ""
    // Does it, with the password.
    property var act: null
    // The password was given, and the answer is awaited.
    property bool waiting: false
    property string problem: ""

    // The window was closed, however that happened.
    signal closed()

    function begin(said, action) {
        what = said
        act = action
        password.text = ""
        problem = ""
        waiting = false
        visible = true
        password.forceActiveFocus()
    }

    function close() {
        visible = false
        waiting = false
        act = null
        closed()
    }

    function confirm() {
        if (password.text === "" || waiting || !act)
            return
        problem = ""
        waiting = true
        const given = password.text
        password.text = ""
        act(given)
    }

    objectName: "firewallPasswordSheet"
    title: "Change the firewall"
    paper: true
    panelWidth: 600
    panelHeight: Math.max(300, words.implicitHeight + 64 + 24 + 32 + 56)
    onDismissed: {
        if (!waiting)
            close()
    }

    Connections {
        target: Firewall
        enabled: sheet.waiting

        function onDone() {
            sheet.close()
        }
        function onFailed(problem) {
            sheet.waiting = false
            sheet.problem = problem
            password.forceActiveFocus()
        }
    }

    Column {
        id: words

        width: parent.width
        spacing: 16

        PasswordHeading {
            width: parent.width
            title: "Enter your password"
            text: sheet.what
            textName: "firewallChange"
        }
        Field {
            id: password

            inputName: "firewallPassword"
            width: parent.width
            height: 56
            secret: true
            showable: true
            eyeName: "firewallPasswordEye"
            readOnly: sheet.waiting
            placeholder: "Your password"
            onAccepted: sheet.confirm()
            KeyNavigation.down: ok
        }
        Text {
            objectName: "firewallPasswordProblem"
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

            objectName: "firewallPasswordCancel"
            enabled: !sheet.waiting
            text: "Cancel"
            KeyNavigation.right: ok
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.close()
        }
        BarButton {
            id: ok

            objectName: "firewallPasswordOk"
            enabled: !sheet.waiting && password.text !== ""
            primary: true
            strong: Theme.forest
            text: "Change"
            KeyNavigation.left: cancel
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.confirm()
        }
    }
}
