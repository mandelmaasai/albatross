import QtQuick

// Asks whether to update Firefox, when a newer one was found as it started. Only
// pressing: Update, Not now, or never asking again.
Sheet {
    id: sheet

    // Update was pressed.
    signal accepted()
    // The window was closed, however that happened.
    signal closed()

    function begin() {
        visible = true
        update.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    objectName: "firefoxSheet"
    title: "Update Firefox?"
    panelWidth: 620
    panelHeight: 330
    onDismissed: close()

    Text {
        objectName: "firefoxExplanation"
        width: parent.width
        wrapMode: Text.Wrap
        text: "A new version of Firefox is ready" + (Updater.firefox !== "" ? " (" + Updater.firefox + ")" : "")
              + ". It closes holes that others could get in through.\n\n"
              + "Firefox closes while it is updated, and opens again by itself. Pages that are "
              + "open now are closed. It takes a minute or two."
        color: Theme.label
        font.pixelSize: 16
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: never

            objectName: "firefoxNever"
            text: "Don't ask again"
            KeyNavigation.right: later
            KeyNavigation.tab: later
            onClicked: {
                Prefs.firefoxUpdates = false
                sheet.close()
            }
        }
        BarButton {
            id: later

            objectName: "firefoxLater"
            text: "Not now"
            KeyNavigation.left: never
            KeyNavigation.right: update
            KeyNavigation.tab: update
            KeyNavigation.backtab: never
            onClicked: sheet.close()
        }
        BarButton {
            id: update

            objectName: "firefoxUpdate"
            primary: true
            text: "Update"
            KeyNavigation.left: later
            KeyNavigation.backtab: later
            onClicked: {
                sheet.close()
                sheet.accepted()
            }
        }
    }
    Text {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 60
        wrapMode: Text.Wrap
        text: "You can turn the question on and off under Settings, About."
        color: Theme.muted
        font.pixelSize: 14
    }
}
