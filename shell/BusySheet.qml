import QtQuick

// Asks before the computer is shut down, restarted or logged out of while
// something is being added, removed or updated.
Sheet {
    id: sheet

    // "logout", "restart" or "shutdown".
    property string key

    signal accepted(string key)
    signal closed()

    function begin(wanted) {
        key = wanted
        visible = true
        wait.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    objectName: "busySheet"
    title: "Not finished yet"
    panelHeight: 240
    onDismissed: close()

    Text {
        objectName: "busyExplanation"
        width: parent.width
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        text: Jobs.updating
              ? "Albatross is being updated. If you go on now, the computer may not start again."
              : Jobs.updatingFirefox
              ? "Firefox is being updated. If you go on now, it may not start again."
              : Jobs.working.length > 0
                ? (Jobs.working[0].removing ? "Removing " : "Adding ") + Jobs.working[0].name
                  + " is not finished. If you go on now, it may not work."
                : "It is finished now."
        color: Theme.label
        font.pixelSize: 16
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: go

            objectName: "goOnAnyway"
            text: sheet.key === "logout" ? "Log out anyway"
                  : sheet.key === "restart" ? "Restart anyway" : "Shut down anyway"
            danger: true
            KeyNavigation.tab: wait
            KeyNavigation.backtab: wait
            KeyNavigation.right: wait
            onClicked: {
                const key = sheet.key
                sheet.close()
                sheet.accepted(key)
            }
        }
        BarButton {
            id: wait

            objectName: "waitForJob"
            text: "Wait"
            KeyNavigation.tab: go
            KeyNavigation.backtab: go
            KeyNavigation.left: go
            onClicked: sheet.close()
        }
    }
}
