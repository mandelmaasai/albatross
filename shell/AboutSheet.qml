import QtQuick

// About the app, from the ?: the picture it greets with, without its buttons
// (images/welcome/), and a few words about what it is. Esc or the cross closes it,
// and the keys go back to the ?.
Sheet {
    id: about

    // The app's name, its picture and what to say.
    property string app
    property url picture
    property string text
    // Where the keys go back to: the ?.
    property Item back: null

    function begin(from) {
        back = from
        visible = true
        forceActiveFocus()
    }

    objectName: "aboutSheet"
    title: "About " + app
    closable: true
    panelWidth: 640
    panelHeight: 64 + content.implicitHeight + 24
    onDismissed: {
        visible = false
        back?.forceActiveFocus()
    }

    Column {
        id: content

        width: parent.width
        spacing: 16

        Rectangle {
            width: parent.width
            // The picture's shape, 952 by 560.
            height: Math.round(width * 560 / 952)
            clip: true
            color: Theme.night

            Image {
                objectName: "aboutPicture"
                anchors.fill: parent
                // Read only while shown, and not kept afterwards.
                source: about.visible ? about.picture : ""
                asynchronous: true
                cache: false
                smooth: true
                fillMode: Image.PreserveAspectCrop
            }
        }
        Text {
            objectName: "aboutText"
            width: parent.width
            wrapMode: Text.Wrap
            text: about.text
            color: Theme.text
            font.pixelSize: 18
        }
    }
}
