import QtQuick

// The soft shadow under a card or a dialog, a little below it. One small picture,
// stretched to the size of what it lies under (design/brand/shadow.py), so it costs
// nothing to draw, also without a graphics card.
BorderImage {
    // How far it reaches past the edge, as drawn in the picture.
    readonly property int reach: 24

    anchors.fill: parent
    anchors.margins: -reach
    anchors.topMargin: -reach + 4
    anchors.bottomMargin: -reach - 4
    z: -1
    source: "images/shadow.png"
    // The width of the reach and of the corner.
    border { left: 42; right: 42; top: 42; bottom: 42 }
}
