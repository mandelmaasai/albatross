pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// Signing in to a mail service or a cloud drive, in Albatross's own view.
FocusScope {
    id: form

    property string heading
    property string explanation
    // What to type, as {key, label, value, secret}.
    property var fields: []
    property string action: "Sign in"
    // Waiting for the company: a code to type there, or one to type here.
    property bool waiting: false
    property string code
    property url codePage
    property bool asksForCode: false
    property string notice
    // For an app with a light theme.
    property bool light: false
    readonly property color words: light ? "#14213d" : "white"
    readonly property color faint: light ? "#4a5578" : "#c8d3ea"

    signal submitted(var values)
    signal codeSubmitted(string code)
    signal cancelled()
    signal webChosen()

    function enter() {
        if (waiting && asksForCode)
            codeField.forceActiveFocus()
        else if (waiting)
            cancel.forceActiveFocus()
        else if (inputs.count > 0)
            (inputs.itemAt(0) as Field).forceActiveFocus()
        else
            submit.forceActiveFocus()
    }

    function send() {
        const values = {}
        for (let i = 0; i < inputs.count; ++i) {
            const input = inputs.itemAt(i) as Field
            values[fields[i].key] = input.text.trim()
        }
        submitted(values)
    }

    function step(forward) {
        const at = form.Window.activeFocusItem
        if (at)
            at.nextItemInFocusChain(forward).forceActiveFocus()
    }

    Keys.onDownPressed: step(true)
    Keys.onUpPressed: step(false)

    Flickable {
        anchors.fill: parent
        clip: true
        contentHeight: column.height + 48
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: column

            anchors.horizontalCenter: parent.horizontalCenter
            y: 24
            width: Math.min(560, form.width - 32)
            spacing: 14

            Text {
                width: parent.width
                text: form.heading
                color: form.words
                font.pixelSize: 24
                font.bold: true
                wrapMode: Text.Wrap
            }
            Text {
                width: parent.width
                text: form.explanation
                textFormat: Text.PlainText
                color: form.faint
                font.pixelSize: 16
                wrapMode: Text.Wrap
            }
            Repeater {
                id: inputs

                model: form.fields

                delegate: Field {
                    required property var modelData
                    required property int index

                    // Where the keyboard goes when the form is entered.
                    focus: index === 0

                    visible: !form.waiting
                    width: column.width
                    inputName: "field-" + modelData.key
                    placeholder: modelData.label
                    secret: modelData.secret === true
                    text: modelData.value ?? ""
                    onAccepted: form.send()
                }
            }
            Text {
                objectName: "signInCode"
                width: parent.width
                visible: form.waiting && form.code !== ""
                horizontalAlignment: Text.AlignHCenter
                text: form.code
                textFormat: Text.PlainText
                color: form.words
                font.pixelSize: 40
                font.bold: true
                font.letterSpacing: 4
            }
            Text {
                width: parent.width
                visible: form.waiting
                text: form.code !== ""
                      ? "Open " + form.codePage + " on this computer or your phone and type the code."
                      : form.asksForCode ? "Sign in on the page that opened, and copy the code it shows here."
                                         : "Sign in on the page that opened in the browser, then come back."
                textFormat: Text.PlainText
                color: form.faint
                font.pixelSize: 16
                wrapMode: Text.Wrap
            }
            Field {
                id: codeField

                visible: form.waiting && form.asksForCode
                width: parent.width
                inputName: "field-code"
                placeholder: "Code"
                onAccepted: form.codeSubmitted(codeField.text.trim())
            }
            Text {
                objectName: "signInNotice"
                width: parent.width
                visible: form.notice !== ""
                text: form.notice
                textFormat: Text.PlainText
                color: form.light ? "#b3261e" : "#ffd7d2"
                font.pixelSize: 16
                wrapMode: Text.Wrap
            }
            Flow {
                width: parent.width
                spacing: 10

                BarButton {
                    id: submit

                    objectName: "signInButton"
                    visible: !form.waiting
                    light: form.light
                    checked: true
                    text: form.action
                    onClicked: form.send()
                }
                BarButton {
                    objectName: "codeButton"
                    visible: form.waiting && form.asksForCode
                    light: form.light
                    checked: true
                    text: "Continue"
                    onClicked: form.codeSubmitted(codeField.text.trim())
                }
                BarButton {
                    objectName: "openPage"
                    visible: form.waiting && form.codePage.toString() !== ""
                    light: form.light
                    text: "Open the page"
                    onClicked: Qt.openUrlExternally(form.codePage)
                }
                BarButton {
                    id: cancel

                    objectName: "cancelSignIn"
                    visible: form.waiting
                    light: form.light
                    text: "Cancel"
                    onClicked: form.cancelled()
                }
                BarButton {
                    objectName: "useWeb"
                    visible: !form.waiting
                    light: form.light
                    text: "Use the web page instead"
                    onClicked: form.webChosen()
                }
            }
        }
    }
}
