import QtQuick

// Asks before Steam is added or removed, and says what that means.
Sheet {
    id: sheet

    property bool removing: false

    // OK or Remove was pressed.
    signal accepted(bool removing)
    // The window was closed, however that happened.
    signal closed()

    function begin(remove) {
        removing = remove
        visible = true
        cancel.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    objectName: "steamSheet"
    title: removing ? "Remove Steam?" : "Add Steam?"
    panelHeight: removing ? 220 : 420
    onDismissed: close()

    Text {
        objectName: "steamExplanation"
        width: parent.width
        wrapMode: Text.Wrap
        text: sheet.removing
              ? "Steam is removed from this computer. Games you have downloaded stay on it, and "
                + "are there if you add Steam again."
              : "About 1 GB is downloaded, and Steam takes about 3 GB of room. Each game needs "
                + "more, often many GB.\n\n"
                + "Many games made for Windows work, but not all. It works best with 4 GB of "
                + "memory or more.\n\n"
                + "You need a Steam account. Steam is made by the company Valve, which sees what "
                + "you do in it. It comes from Flathub, and was not packed by Valve."
        color: Theme.label
        font.pixelSize: 16
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancel

            objectName: "cancelSteam"
            text: "Cancel"
            KeyNavigation.tab: confirm
            KeyNavigation.backtab: confirm
            KeyNavigation.right: confirm
            onClicked: sheet.close()
        }
        BarButton {
            id: confirm

            objectName: "confirmSteam"
            text: sheet.removing ? "Remove" : "OK"
            danger: sheet.removing
            KeyNavigation.tab: cancel
            KeyNavigation.backtab: cancel
            KeyNavigation.left: cancel
            onClicked: {
                const removing = sheet.removing
                sheet.close()
                sheet.accepted(removing)
            }
        }
    }
}
