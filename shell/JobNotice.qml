import QtQuick

// A few words about an app or an update that is ready, or did not work. It never
// takes the highlight, and clicks go through it unless it is to be closed.
Rectangle {
    id: notice

    objectName: "jobNotice"
    visible: Jobs.message !== ""
    width: Math.min(420, words.implicitWidth + 40)
    height: words.height + 22
    radius: 16
    color: Theme.panel
    border.color: Jobs.failure ? Theme.danger : Theme.edge
    border.width: Jobs.failure ? 3 : 1

    Text {
        id: words

        objectName: "jobNoticeText"
        anchors.centerIn: parent
        width: Math.min(implicitWidth, 380)
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        text: Jobs.message
        color: Theme.text
        font.pixelSize: 17
    }

    MouseArea {
        anchors.fill: parent
        enabled: Jobs.failure
        onClicked: Jobs.dismiss()
    }
}
