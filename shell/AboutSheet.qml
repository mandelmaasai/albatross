import QtQuick

// About the app, from the ?: the picture it greets with, without its buttons
// (images/welcome/), and a few words about what it is. Esc or the cross closes it,
// and the keys go back to the ?.
AlbatrossGuide {
    id: about

    // The app's name; its picture and what to say are as in AlbatrossGuide.
    property string app
    // The picture's own size, for its shape.
    property size drawn: Qt.size(952, 560)
    // Where the keys go back to: the ?.
    property Item back: null

    function begin(from) {
        back = from
        visible = true
        closeButton.forceActiveFocus()
    }

    objectName: "aboutSheet"
    title: "About " + app
    names: "about"
    layout: "panorama"
    pictureShape: drawn.height / drawn.width
    onDismissed: {
        visible = false
        back?.forceActiveFocus()
    }
}
