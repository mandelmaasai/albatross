import QtQuick

// Asks before an email account is removed from Albatross.
Sheet {
    id: sheet

    // As Mails lists it.
    property var account: null

    // The window was closed, and whether the account was removed.
    signal closed(bool removed)

    function begin(which) {
        account = which
        visible = true
        keep.forceActiveFocus()
    }

    function close(removed) {
        visible = false
        account = null
        closed(removed)
    }

    objectName: "removeMailSheet"
    title: "Remove " + (account?.name ?? "") + "?"
    panelWidth: 560
    panelHeight: 260
    onDismissed: close(false)

    MailBox {
        id: box
    }

    Text {
        width: parent.width
        wrapMode: Text.Wrap
        text: "It goes away from Albatross. Your mail stays where it is, and you can add the "
              + "account again."
        color: Theme.text
        font.pixelSize: 17
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 10

        BarButton {
            id: keep

            objectName: "keepMail"
            text: "Cancel"
            onClicked: sheet.close(false)
            Keys.onRightPressed: remove.forceActiveFocus()
        }
        BarButton {
            id: remove

            objectName: "removeMailYes"
            danger: true
            text: "Remove"
            onClicked: {
                box.forget(sheet.account.key)
                Mails.remove(sheet.account.key)
                sheet.close(true)
            }
            Keys.onLeftPressed: keep.forceActiveFocus()
        }
    }
}
