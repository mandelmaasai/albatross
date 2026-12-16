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
    // Albatross has an app of its own registered: then only "Sign in" is pressed, and the
    // fields for the user's own app are behind "Use my own app".
    property bool registered: false
    property string registeredExplanation
    // Starts with the user's own app, when one was used before.
    property bool startWithOwn: false
    property bool own: startWithOwn
    readonly property bool simple: registered && !own
    readonly property color words: Theme.text
    readonly property color faint: Theme.label

    signal submitted(var values)
    signal codeSubmitted(string code)
    signal cancelled()
    signal webChosen()

    function enter() {
        if (waiting && asksForCode)
            codeField.forceActiveFocus()
        else if (waiting)
            cancel.forceActiveFocus()
        else if (inputs.count > 0 && !simple)
            (inputs.itemAt(0) as Field).forceActiveFocus()
        else
            submit.forceActiveFocus()
    }

    function send() {
        const values = {}
        if (simple) {
            submitted(values)
            return
        }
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
                text: form.simple ? form.registeredExplanation : form.explanation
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

                    visible: !form.waiting && !form.simple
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
                color: Theme.danger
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
                    checked: true
                    text: form.action
                    onClicked: form.send()
                }
                BarButton {
                    objectName: "codeButton"
                    visible: form.waiting && form.asksForCode
                    checked: true
                    text: "Continue"
                    onClicked: form.codeSubmitted(codeField.text.trim())
                }
                BarButton {
                    objectName: "openPage"
                    visible: form.waiting && form.codePage.toString() !== ""
                    text: "Open the page"
                    onClicked: Qt.openUrlExternally(form.codePage)
                }
                BarButton {
                    id: cancel

                    objectName: "cancelSignIn"
                    visible: form.waiting
                    text: "Cancel"
                    onClicked: form.cancelled()
                }
                BarButton {
                    objectName: "useOwnApp"
                    visible: !form.waiting && form.registered && !form.own
                    text: "Use my own app"
                    onClicked: {
                        form.own = true
                        form.enter()
                    }
                }
                BarButton {
                    objectName: "useRegistered"
                    visible: !form.waiting && form.registered && form.own
                    text: "Use Albatross's app"
                    onClicked: {
                        form.own = false
                        form.enter()
                    }
                }
                BarButton {
                    objectName: "useWeb"
                    visible: !form.waiting
                    text: "Use the web page instead"
                    onClicked: form.webChosen()
                }
            }
        }
    }
}
