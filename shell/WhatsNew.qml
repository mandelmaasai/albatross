pragma ComponentBehavior: Bound

import QtQuick
import "news.js" as News

// What's new, once after an update (Main.qml), and from Details by a new version under
// Settings, About, Updates. Each thing with a picture and a sentence. Esc or Close
// closes it.
AlbatrossGuide {
    id: sheet

    // As in news.js.
    property var news: []
    readonly property var items: news.reduce((all, entry) => all.concat(entry.items), [])

    signal closed()

    // All there is, for Settings.
    function beginAll() {
        begin(News.list)
    }

    function begin(entries) {
        news = entries
        visible = true
        scroller.forceActiveFocus()
    }

    objectName: "whatsNew"
    title: "What's new"
    names: "whatsNew"
    layout: "left"
    picture: "images/background-aurora.jpg"
    cardWidth: 680
    bodyHeight: Math.min(500, list.implicitHeight)
    onDismissed: {
        visible = false
        closed()
    }

    ReadingArea {
        id: scroller

        anchors.fill: parent
        contentHeight: list.implicitHeight

        Column {
            id: list

            width: scroller.width - 16
            spacing: 20

            Repeater {
                model: sheet.items

                delegate: Row {
                    id: item

                    required property var modelData

                    width: list.width
                    spacing: 16

                    Image {
                        source: item.modelData.icon
                        sourceSize: Qt.size(44 * Pixels.stage, 44 * Pixels.stage)
                        width: 44
                        height: 44
                    }
                    Column {
                        width: parent.width - x
                        spacing: 2

                        Text {
                            objectName: "newsTitle"
                            width: parent.width
                            wrapMode: Text.Wrap
                            text: item.modelData.title
                            color: Theme.text
                            font.pixelSize: 18
                            font.weight: Font.Medium
                        }
                        Text {
                            width: parent.width
                            wrapMode: Text.Wrap
                            text: item.modelData.text
                            color: Theme.label
                            font.pixelSize: 17
                        }
                    }
                }
            }
        }
    }
}
