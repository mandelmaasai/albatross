import QtQuick

// Ask in Inks, in the column at the left, in place of the table of contents, from
// when an AI assistant is asked about the chosen text until its answer is put in
// place or passed by (Editor.qml): what was asked about, and, once the answer is
// copied in the assistant's app, the answer with Put in place. Esc passes it by.
FocusScope {
    id: panel

    // The assistant, as "Claude".
    property string name
    // What was asked, short: "More formal", or the question written.
    property string question
    // The text asked about.
    property string text
    // The answer copied in the assistant's app; empty until there is one.
    property string answer

    signal putWanted()
    signal passWanted()
    // The assistant's app again, with the same question.
    signal againWanted()

    // Onto Put in place once there is an answer, else onto the app.
    function start() {
        (panel.answer !== "" ? putButton : againButton).forceActiveFocus()
    }

    objectName: "askPanel"
    Keys.onEscapePressed: panel.passWanted()

    Rectangle {
        anchors.fill: parent
        radius: Theme.cardRadius
        color: Theme.panel
        border.color: Theme.line
    }

    // As the table of contents, whose place it takes.
    Text {
        id: title

        x: 22
        y: 20
        text: "Ask " + panel.name
        color: Theme.label
        font.pixelSize: 13
        font.bold: true
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 1.2
    }
    Rectangle {
        id: line

        anchors.top: title.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 18
        anchors.topMargin: 12
        height: 1
        color: Theme.line
    }

    Flickable {
        anchors.top: line.bottom
        anchors.bottom: buttons.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 22
        anchors.topMargin: 14
        anchors.bottomMargin: 12
        clip: true
        contentHeight: words.height
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: words

            width: parent.width
            spacing: 8

            Text {
                objectName: "askPanelQuestion"
                width: parent.width
                wrapMode: Text.Wrap
                maximumLineCount: 3
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: panel.question
                color: Theme.text
                font.pixelSize: 16
                font.bold: true
            }
            // What somebody wrote, set off by a line at its side.
            Item {
                width: parent.width
                height: asked.height

                Rectangle {
                    width: 3
                    height: parent.height
                    radius: 1
                    color: Theme.line
                }
                Text {
                    id: asked

                    x: 12
                    width: parent.width - x
                    wrapMode: Text.Wrap
                    maximumLineCount: 4
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: panel.text
                    color: Theme.muted
                    font.pixelSize: 15
                }
            }
            Text {
                objectName: "askPanelHint"
                width: parent.width
                topPadding: 6
                visible: panel.answer === ""
                wrapMode: Text.Wrap
                text: "Send it in " + panel.name + ", then copy the answer. It can be put in place of the text here."
                color: Theme.muted
                font.pixelSize: 15
            }
            // The answer, once it is copied.
            Column {
                objectName: "putAnswer"
                width: parent.width
                topPadding: 6
                spacing: 8
                visible: panel.answer !== ""

                Text {
                    text: "Answer"
                    color: Theme.label
                    font.pixelSize: 13
                    font.bold: true
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: 1.2
                }
                Rectangle {
                    width: parent.width
                    height: answerText.implicitHeight + 20
                    radius: 8
                    color: Theme.accentSoft

                    Text {
                        id: answerText

                        objectName: "askPanelAnswer"
                        x: 10
                        y: 10
                        width: parent.width - 20
                        wrapMode: Text.Wrap
                        maximumLineCount: 12
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: panel.answer
                        color: Theme.text
                        font.pixelSize: 15
                    }
                }
            }
        }
    }

    // One under the other, for a finger and the controller too.
    Column {
        id: buttons

        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 12
        spacing: 8

        BarButton {
            id: putButton

            objectName: "putAnswerButton"
            width: parent.width
            visible: panel.answer !== ""
            text: "Put in place"
            primary: true
            KeyNavigation.down: passButton
            onClicked: panel.putWanted()
        }
        BarButton {
            id: againButton

            objectName: "askAgainButton"
            width: parent.width
            visible: panel.answer === ""
            text: "Open " + panel.name
            primary: true
            KeyNavigation.down: passButton
            onClicked: panel.againWanted()
        }
        BarButton {
            id: passButton

            objectName: "passAnswerButton"
            width: parent.width
            text: panel.answer !== "" ? "Not now" : "Close"
            KeyNavigation.up: panel.answer !== "" ? putButton : againButton
            onClicked: panel.passWanted()
        }
    }
}
