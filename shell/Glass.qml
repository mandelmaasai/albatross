import QtQuick

// A round window of frosted glass, with no colour of its own and a thin rim:
// what the bird, Settings and the power button sit in.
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
        color: "transparent"
        border.color: glass.highlighted ? "#8fc4ff" : "#8cb4d2ff"
        border.width: glass.highlighted ? 4 : 1
    }
}
