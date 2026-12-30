import QtQuick

// The signature, in Emails: from the gear, or from Signature in a mail being written
// when there is none yet. Saved as it is written, and the mail stays as it was.
Sheet {
    id: sheet

    // Where the keys go back to when it closes, such as Signature in the mail.
    property Item back: null

    signal closed()

    function begin(from) {
        back = from
        signature.text = Prefs.signature
        visible = true
        signature.forceActiveFocus()
        signature.cursorPosition = signature.length
    }

    function close() {
        visible = false
        if (back && back.visible)
            back.forceActiveFocus()
        else
            closed()
    }

    objectName: "signatureSheet"
    title: "Signature"
    closable: true
    panelWidth: 560
    panelHeight: 64 + body.implicitHeight + 24
    onDismissed: close()

    Column {
        id: body

        width: parent.width
        spacing: 12

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Your sign-off, ready to add to any email."
            color: Theme.label
            font.pixelSize: 17
        }
        Rectangle {
            width: parent.width
            height: Math.max(130, signature.height + 24)
            radius: 8
            color: Theme.panel
            border.color: signature.activeFocus ? Theme.focus : Theme.edge
            border.width: signature.activeFocus ? 3 : 2

            Text {
                anchors.fill: parent
                anchors.margins: 12
                visible: signature.text === ""
                wrapMode: Text.Wrap
                text: "Name, phone number…"
                color: Theme.muted
                font.pixelSize: 17
            }
            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.IBeamCursor
                onClicked: signature.forceActiveFocus()
            }
            TextEdit {
                id: signature

                objectName: "signatureText"
                x: 12
                y: 12
                width: parent.width - 24
                wrapMode: TextEdit.Wrap
                textFormat: TextEdit.PlainText
                color: Theme.text
                selectionColor: Theme.selection
                selectedTextColor: Theme.text
                selectByMouse: true
                activeFocusOnTab: true
                font.pixelSize: 17
                onTextChanged: {
                    if (sheet.visible)
                        Prefs.signature = text
                }
                // Tab is not a letter here: it goes on.
                Keys.onTabPressed: signatureNew.forceActiveFocus()
                Keys.onBacktabPressed: signatureNew.forceActiveFocus()
                // Down from the last line goes on to the box below.
                Keys.onDownPressed: event => {
                    event.accepted = cursorRectangle.y + cursorRectangle.height
                                     >= contentHeight - 4
                    if (event.accepted)
                        signatureNew.forceActiveFocus()
                }
            }
        }
        Text {
            width: parent.width
            text: "Saved automatically."
            color: Theme.muted
            font.pixelSize: 15
        }
        CheckBox {
            id: signatureNew

            objectName: "signatureNew"
            width: parent.width
            text: "Add to new emails"
            about: "Replies too. Signature takes it away again."
            checked: Prefs.signatureNew
            onToggled: Prefs.signatureNew = !Prefs.signatureNew
            KeyNavigation.tab: signature
            KeyNavigation.backtab: signature
            KeyNavigation.up: signature
        }
    }
}
