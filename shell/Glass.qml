import QtQuick

// A round window of frosted glass, tinted light grey, with a thin rim:
// what Settings, the power button and the others by the half circle sit in.
Frost {
    id: glass

    property Image picture: null
    property point center
    property real radius
    property bool highlighted: false

    x: center.x - radius
    y: center.y - radius
    width: 2 * radius
    height: width
    backdrop: picture
    // An address is read as it was written, so it is completed here.
    source: picture ? Qt.resolvedUrl(picture.source) : ""

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: "#d9f5f5f4"
        border.color: glass.highlighted ? Theme.focus : Theme.edge
        border.width: glass.highlighted ? 4 : 2
    }
}
