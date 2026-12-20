pragma ComponentBehavior: Bound

import QtQuick

// A colour and a picture to choose, for a group or for an app that has no icon
// of its own. One thing is highlighted at a time: the arrows move along a row,
// and up or down goes to the other row, and then out.
FocusScope {
    id: chooser

    // From Nordic nature (design/brand/README.md): lingonberry, cloudberry, pine
    // bark, moss, spruce forest, aurora green, fjord, winter night, heather, stone.
    readonly property var colours: ["#9e413a", "#b8692a", "#8c6a48", "#5b7536", "#174f43",
                                    "#397b70", "#466b8f", "#06283b", "#7b5a8e", "#5b6475"]
    readonly property var pictures: ["star", "heart", "folder", "music", "game", "work",
                                     "book", "camera", "globe", "home", "bolt", "chat"]
    // What is chosen.
    property string tint: colours[0]
    property string glyph: pictures[0]
    // Which row has the highlight, and where in it.
    property int row: 0
    property int column: 0

    signal leftAbove()
    signal leftBelow()

    implicitWidth: 460
    implicitHeight: 38 + 12 + 2 * 56 + 8

    function choose(kind, value) {
        if (kind === 0)
            tint = colours[value]
        else
            glyph = pictures[value]
    }

    Keys.onPressed: event => {
        const count = row === 0 ? colours.length : pictures.length
        // Both rows hold ten, or twelve in two lines of six.
        if (event.key === Qt.Key_Left) {
            column = (column + count - 1) % count
        } else if (event.key === Qt.Key_Right) {
            column = (column + 1) % count
        } else if (event.key === Qt.Key_Up) {
            if (row === 0) {
                chooser.leftAbove()
            } else if (column >= 6) {
                column -= 6
            } else {
                row = 0
                column = Math.min(column, colours.length - 1)
            }
        } else if (event.key === Qt.Key_Down) {
            if (row === 0) {
                row = 1
                column = Math.min(column, 5)
            } else if (column < 6) {
                column += 6
            } else {
                chooser.leftBelow()
            }
        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                   || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                chooser.choose(row, column)
        } else {
            return
        }
        event.accepted = true
    }

    Column {
        spacing: 12

        Flow {
            width: chooser.width
            spacing: 8

            Repeater {
                model: chooser.colours

                delegate: Rectangle {
                    id: swatch

                    required property int index
                    required property string modelData

                    objectName: "tint-" + index
                    width: 38
                    height: 38
                    radius: 19
                    color: modelData
                    border.width: chooser.activeFocus && chooser.row === 0
                                  && chooser.column === index ? 4 : chooser.tint === modelData ? 3 : 0
                    border.color: chooser.activeFocus && chooser.row === 0
                                  && chooser.column === index ? Theme.focus : Theme.text

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            chooser.forceActiveFocus()
                            chooser.row = 0
                            chooser.column = swatch.index
                            chooser.choose(0, swatch.index)
                        }
                    }
                }
            }
        }
        Flow {
            // Six in a line, which is what the arrows count with.
            width: 6 * 64 - 8
            spacing: 8

            Repeater {
                model: chooser.pictures

                delegate: Rectangle {
                    id: picture

                    required property int index
                    required property string modelData

                    objectName: "glyph-" + modelData
                    width: 56
                    height: 56
                    radius: 28
                    color: chooser.tint
                    opacity: chooser.glyph === modelData ? 1 : 0.55
                    border.width: chooser.activeFocus && chooser.row === 1
                                  && chooser.column === index ? 4 : chooser.glyph === modelData ? 3 : 0
                    border.color: chooser.activeFocus && chooser.row === 1
                                  && chooser.column === index ? Theme.focus : Theme.text

                    Image {
                        anchors.centerIn: parent
                        source: "images/glyphs/" + picture.modelData + ".svg"
                        sourceSize: Qt.size(32, 32)
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            chooser.forceActiveFocus()
                            chooser.row = 1
                            chooser.column = picture.index
                            chooser.choose(1, picture.index)
                        }
                    }
                }
            }
        }
    }
}
