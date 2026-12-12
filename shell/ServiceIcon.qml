import QtQuick

// The icon of a chat or cloud drive, on a white tile so that they look alike.
// The pictures are the services' own, unchanged.
Rectangle {
    // A file in images/services.
    property string icon
    property int size: 30

    width: size
    height: size
    radius: size / 4
    color: "white"

    Image {
        anchors.centerIn: parent
        source: parent.icon === "" ? "" : "images/services/" + parent.icon
        sourceSize: Qt.size(parent.size * 2, parent.size * 2)
        width: Math.round(parent.size * 0.8)
        height: width
        fillMode: Image.PreserveAspectFit
    }
}
