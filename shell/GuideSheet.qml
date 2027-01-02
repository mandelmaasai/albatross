pragma ComponentBehavior: Bound

import QtQuick
import "guide.js" as Guide

// The user guide, under the ? of each app and in Settings, About: the chapters at the
// left and the chosen one at the right. It opens on the chapter of the app. Up and
// Down go between the chapters, Right (or Enter) into the text, where they move it,
// and Left back. It is part of Albatross, so it needs no network.
AlbatrossGuide {
    id: sheet

    // The app it was opened from, or empty.
    property string app
    property int chosen: 0
    readonly property var chapter: Guide.chapters[chosen]

    signal closed()

    function begin() {
        chosen = Guide.chapterOf(app)
        visible = true
        chapterList.forceActiveFocus()
    }

    onChosenChanged: reading.contentY = 0

    objectName: "guideSheet"
    title: "User guide"
    names: "userGuide"
    closeName: "guideClose"
    cardWidth: 940
    bodyHeight: 550
    onDismissed: {
        visible = false
        closed()
    }

    ListView {
        id: chapterList

        objectName: "guideChapters"
        width: Math.min(250, parent.width * 0.34)
        height: parent.height
        clip: true
        spacing: 2
        boundsBehavior: Flickable.StopAtBounds
        activeFocusOnTab: true
        model: Guide.chapters
        currentIndex: sheet.chosen
        KeyNavigation.tab: reading

        Keys.onPressed: event => {
            switch (event.key) {
            case Qt.Key_Up: sheet.chosen = Math.max(0, sheet.chosen - 1); break
            case Qt.Key_Down: sheet.chosen = Math.min(count - 1, sheet.chosen + 1); break
            case Qt.Key_Right:
            case Qt.Key_Return:
            case Qt.Key_Enter: reading.forceActiveFocus(); break
            default: return
            }
            event.accepted = true
        }

        delegate: Rectangle {
            id: row

            required property var modelData
            required property int index
            readonly property bool current: sheet.chosen === index

            objectName: "guide-" + modelData.key
            width: ListView.view.width
            height: 48
            radius: 12
            color: current ? Theme.accentSoft : area.containsMouse ? Theme.hover : "transparent"
            border.color: Theme.focus
            border.width: current && chapterList.activeFocus ? 3 : 0

            Image {
                x: 10
                anchors.verticalCenter: parent.verticalCenter
                source: row.modelData.icon
                sourceSize: Qt.size(28 * Pixels.stage, 28 * Pixels.stage)
                width: 28
                height: 28
            }
            Text {
                x: 48
                width: parent.width - x - 8
                anchors.verticalCenter: parent.verticalCenter
                elide: Text.ElideRight
                text: row.modelData.title
                color: Theme.text
                font.pixelSize: 17
                font.weight: row.current ? Font.Medium : Font.Normal
            }
            MouseArea {
                id: area

                anchors.fill: parent
                hoverEnabled: true
                onClicked: {
                    sheet.chosen = row.index
                    chapterList.forceActiveFocus()
                }
            }
        }
    }
    Rectangle {
        x: chapterList.width + 12
        width: 1
        height: parent.height
        color: Theme.line
    }
    ReadingArea {
        id: reading

        objectName: "guideText"
        x: chapterList.width + 28
        width: parent.width - x
        height: parent.height
        contentHeight: words.implicitHeight
        KeyNavigation.backtab: chapterList
        Keys.onLeftPressed: chapterList.forceActiveFocus()

        Column {
            id: words

            width: reading.width - 20
            spacing: 18

            Text {
                objectName: "guideTitle"
                width: parent.width
                wrapMode: Text.Wrap
                text: sheet.chapter.title
                color: Theme.text
                font.pixelSize: 24
                font.bold: true
            }
            Repeater {
                model: sheet.chapter.parts

                // A part: its moving picture, and beside it a few words.
                delegate: Row {
                    id: part

                    required property var modelData

                    width: words.width
                    spacing: 20

                    GuideShow {
                        kind: part.modelData.show?.kind ?? "pictures"
                        pictures: part.modelData.show?.pictures ?? []
                        formula: part.modelData.show?.formula ?? "=A1+A2"
                        moving: sheet.visible
                    }
                    Column {
                        width: parent.width - 200
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 4

                        Text {
                            width: parent.width
                            wrapMode: Text.Wrap
                            text: part.modelData.title
                            color: Theme.text
                            font.pixelSize: 18
                            font.weight: Font.Medium
                        }
                        Text {
                            width: parent.width
                            wrapMode: Text.Wrap
                            text: part.modelData.text
                            color: Theme.label
                            font.pixelSize: 17
                            lineHeight: 1.1
                        }
                    }
                }
            }
        }
    }
}
