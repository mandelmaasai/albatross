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
    // Waiting for the company, whose page is open in the browser.
    property bool waiting: false
    property url signInPage
    property string notice
    // Albatross has an app of its own registered: then only "Sign in" is pressed, and the
    // fields for the user's own app are behind "Use my own app".
    property bool registered: false
    property string registeredExplanation
    // Starts with the user's own app, when one was used before.
    property bool startWithOwn: false
    property bool own: startWithOwn
    // Only signing in: neither an app of one's own nor the web page is offered.
    property bool plain: false
    readonly property bool simple: plain ? fields.length === 0 : registered && !own
    // A page of the company's where what is to be typed is made, and what the button
    // that opens it says.
    property url helpPage
    property string helpText
    readonly property color words: Theme.text
    readonly property color faint: Theme.label

    signal submitted(var values)
    signal cancelled()
    signal webChosen()

    function enter() {
        if (waiting)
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

    // The page has been opened in the browser, which may be behind Albatross.
    onWaitingChanged: {
        if (waiting)
            SigningIn.pageOpened()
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
                visible: !form.waiting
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
                    showable: modelData.secret === true
                    text: modelData.value ?? ""
                    onAccepted: form.send()
                }
            }
            Text {
                width: parent.width
                visible: form.waiting
                text: "Sign in on the page that opened in the browser, then come back."
                textFormat: Text.PlainText
                color: form.faint
                font.pixelSize: 16
                wrapMode: Text.Wrap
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
                    objectName: "helpPage"
                    visible: !form.waiting && form.helpText !== ""
                    text: form.helpText
                    onClicked: {
                        Qt.openUrlExternally(form.helpPage)
                        SigningIn.pageOpened()
                    }
                }
                BarButton {
                    objectName: "openPage"
                    visible: form.waiting && form.signInPage.toString() !== ""
                    text: "Open the page again"
                    onClicked: {
                        Qt.openUrlExternally(form.signInPage)
                        SigningIn.pageOpened()
                    }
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
                    visible: !form.plain && !form.waiting && form.registered && !form.own
                    text: "Use my own app"
                    onClicked: {
                        form.own = true
                        form.enter()
                    }
                }
                BarButton {
                    objectName: "useRegistered"
                    visible: !form.plain && !form.waiting && form.registered && form.own
                    text: "Use Albatross's app"
                    onClicked: {
                        form.own = false
                        form.enter()
                    }
                }
                BarButton {
                    objectName: "useWeb"
                    visible: !form.plain && !form.waiting
                    text: "Use the web page instead"
                    onClicked: form.webChosen()
                }
            }
        }
    }
}
