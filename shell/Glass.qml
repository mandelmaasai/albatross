import QtQuick

// A round window of frosted glass, tinted light grey, with a thin rim:
// what Settings, the power button and the others by the half circle sit in.
Frost {
    id: glass

    property Image picture: null
    property point center
    property real radius
    property bool highlighted: false
    property color tint: "#d9f8f6f2"
    // The thin rim, where it is not highlighted.
    property color rim: Theme.edge

    x: center.x - radius
    y: center.y - radius
    width: 2 * radius
    height: width
    backdrop: Theme.solid ? null : picture
    // An address is read as it was written, so it is completed here.
    source: picture && !Theme.solid ? Qt.resolvedUrl(picture.source) : ""

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: Theme.glass(glass.tint)
        border.color: glass.highlighted ? Theme.focus : Theme.glass(glass.rim)
        border.width: glass.highlighted ? 4 : 2
    }
}
