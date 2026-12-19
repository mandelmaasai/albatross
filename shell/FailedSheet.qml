import QtQuick

// What can be done about an app that could not be added.
Sheet {
    id: sheet

    property var job: null

    // "Try again" was chosen.
    signal retry(var job)
    signal closed()

    function begin(failed) {
        job = failed
        visible = true
        again.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    objectName: "failedSheet"
    title: (job?.name ?? "") + " was not added"
    panelHeight: 230
    onDismissed: close()

    Text {
        width: parent.width
        wrapMode: Text.Wrap
        text: "Check that you are online and that there is room on the computer."
        color: Theme.label
        font.pixelSize: 16
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: away

            objectName: "removeFailed"
            text: "Remove"
            danger: true
            KeyNavigation.tab: again
            KeyNavigation.backtab: again
            KeyNavigation.right: again
            onClicked: {
                const key = sheet.job.key
                sheet.close()
                Jobs.forget(key)
            }
        }
        BarButton {
            id: again

            objectName: "retryFailed"
            text: "Try again"
            KeyNavigation.tab: away
            KeyNavigation.backtab: away
            KeyNavigation.left: away
            onClicked: {
                const job = sheet.job
                sheet.close()
                sheet.retry(job)
            }
        }
    }
}
