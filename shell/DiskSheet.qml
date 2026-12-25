import QtQuick

// Encrypting the whole disk, from Settings, Diggy, Storage, in two steps: what it
// means, then the disk's own password. NOT BUILT YET: the last button cannot be
// pressed. It needs a part of the disk that is not encrypted, which the coming
// installation makes (docs/decisions.md, "Encryption").
Sheet {
    id: sheet

    // "about" or "password".
    property string step: "about"
    property string problem: ""

    // The window was closed, however that happened.
    signal closed()

    function begin() {
        step = "about"
        problem = ""
        diskPassword.text = ""
        diskAgain.text = ""
        visible = true
        next.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    objectName: "diskSheet"
    title: step === "about" ? "Encrypt disk" : "A password for the disk"
    paper: step === "password"
    panelWidth: 640
    panelHeight: step === "about" ? 520 : 500
    onDismissed: close()

    Column {
        visible: sheet.step === "about"
        width: parent.width
        spacing: 14

        Text {
            objectName: "diskAbout"
            width: parent.width
            wrapMode: Text.Wrap
            text: "Everything on the computer is encrypted. Without the password nobody can read "
                  + "it, also if the computer is stolen."
            color: Theme.text
            font.pixelSize: 17
        }
        Repeater {
            model: [
                "It is done the next time the computer starts, and takes from 10 minutes to an "
                + "hour. Keep the computer plugged in.",
                "After that, the password is asked for each time the computer starts, before "
                + "Albatross. It is typed on a keyboard: touch and the gamepad do not work there.",
                "If the password is forgotten, everything on the computer is lost."
            ]

            delegate: Row {
                required property string modelData

                width: parent.width
                spacing: 10

                Text {
                    text: "•"
                    color: Theme.text
                    font.pixelSize: 17
                }
                Text {
                    width: parent.width - 24
                    wrapMode: Text.Wrap
                    text: parent.modelData
                    color: Theme.label
                    font.pixelSize: 16
                }
            }
        }
    }

    Column {
        visible: sheet.step === "password"
        width: parent.width
        spacing: 12

        PasswordHeading {
            width: parent.width
            bottomPadding: 4
            title: "A password for the disk"
            text: "Asked for each time the computer starts. Write it down and keep it somewhere safe."
        }
        Field {
            id: diskPassword

            inputName: "diskPassword"
            width: parent.width
            secret: true
            showable: true
            placeholder: "Password for the disk"
            onAccepted: diskAgain.forceActiveFocus()
            KeyNavigation.down: diskAgain
        }
        Field {
            id: diskAgain

            inputName: "diskAgain"
            width: parent.width
            secret: true
            showable: true
            placeholder: "Password once more"
            KeyNavigation.up: diskPassword
            KeyNavigation.down: back
        }
        Rectangle {
            objectName: "diskNotReady"
            width: parent.width
            height: notReady.height + 24
            radius: 10
            color: Theme.mark

            Text {
                id: notReady

                x: 14
                y: 12
                width: parent.width - 28
                wrapMode: Text.Wrap
                text: "Not ready yet. This comes with the new way of installing Albatross, which "
                      + "makes room for it on the disk. Nothing is changed now."
                color: Theme.text
                font.pixelSize: 15
            }
        }
    }

    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: back

            objectName: "diskBack"
            text: sheet.step === "about" ? "Cancel" : "Back"
            KeyNavigation.right: next
            Keys.onUpPressed: {
                if (sheet.step === "password")
                    diskAgain.forceActiveFocus()
            }
            onClicked: {
                if (sheet.step === "about") {
                    sheet.close()
                } else {
                    sheet.step = "about"
                    next.forceActiveFocus()
                }
            }
        }
        BarButton {
            id: next

            objectName: "diskNext"
            primary: true
            strong: sheet.paper ? Theme.forest : Theme.button
            // Not built yet: the last step cannot be taken.
            enabled: sheet.step === "about"
            text: sheet.step === "about" ? "Encrypt disk" : "Encrypt at the next start"
            KeyNavigation.left: back
            onClicked: {
                sheet.step = "password"
                diskPassword.forceActiveFocus()
            }
        }
    }
}
