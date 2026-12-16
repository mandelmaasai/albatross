import QtQuick

// The picture of a person: a round picture from a file, or a picture on a colour, or
// the first letter of the name when none was chosen.
Rectangle {
    id: avatar

    // As in Profiles: empty, {kind: "icon", glyph, tint} or {kind: "image", image}.
    property var picture: ({})
    property string name
    property int size: 44
    readonly property string kind: picture?.kind ?? ""

    objectName: "avatar"
    width: size
    height: size
    radius: size / 2
    color: kind === "icon" ? picture.tint : kind === "image" ? "transparent" : Theme.accent

    Image {
        anchors.fill: parent
        visible: avatar.kind === "image"
        source: avatar.kind === "image" ? picture.image : ""
        sourceSize: Qt.size(avatar.size * 2, avatar.size * 2)
        fillMode: Image.PreserveAspectFit
        asynchronous: true
    }
    Image {
        anchors.centerIn: parent
        visible: avatar.kind === "icon"
        source: avatar.kind === "icon" ? "images/glyphs/" + picture.glyph + ".svg" : ""
        sourceSize: Qt.size(avatar.size * 0.56, avatar.size * 0.56)
    }
    Text {
        anchors.centerIn: parent
        visible: avatar.kind === ""
        text: avatar.name.substring(0, 1).toUpperCase()
        textFormat: Text.PlainText
        color: "white"
        font.pixelSize: avatar.size * 0.5
        font.bold: true
    }
}
