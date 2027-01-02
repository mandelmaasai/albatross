pragma ComponentBehavior: Bound

import QtQuick
import "assistants.js" as AssistantList

// Ask in Inks: what the AI assistant is to do with the text that is chosen, as
// ready choices (More formal, Shorter...) or a question of one's own. The
// assistant's app then opens with the question and the text written in, and
// waits for them to be sent there (src/assistants.h). With both Claude and
// ChatGPT turned on, which of them is chosen at the top.
Sheet {
    id: sheet

    // The assistants with Ask on, each as in assistants.js.
    property var askers: []
    // The one chosen, by its key.
    property string key: ""
    readonly property var chosen: askers.find(one => one.key === key) ?? askers[0] ?? null

    // The question, the chosen text after it.
    signal asked(string key, string question)
    signal cancelled()

    function begin() {
        if (!askers.some(one => one.key === key))
            key = askers[0]?.key ?? ""
        own.text = ""
        visible = true
        Qt.callLater(() => tasks.itemAt(0).forceActiveFocus())
    }

    function ask(question) {
        if (question.trim() === "" || !chosen)
            return
        visible = false
        asked(chosen.key, question.trim())
    }

    function cancel() {
        visible = false
        cancelled()
    }

    objectName: "askSheet"
    title: "Ask " + (chosen?.name ?? "")
    panelWidth: 560
    panelHeight: words.implicitHeight + 64 + 24 + 20 + 56
    onDismissed: cancel()

    Column {
        id: words

        width: parent.width
        spacing: 12

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: (sheet.chosen?.name ?? "") + " opens with your question and the chosen text. Nothing is "
                  + "sent until you send it there. Copy the answer, and Inks offers to put it in "
                  + "place of the text."
            color: Theme.label
            font.pixelSize: 16
        }
        // Which of the two, where both are on.
        Row {
            id: which

            visible: sheet.askers.length > 1
            spacing: 8

            Repeater {
                id: whichButtons

                model: sheet.askers

                delegate: BarButton {
                    required property var modelData
                    required property int index

                    objectName: "askWith-" + modelData.key
                    text: modelData.name
                    picture: modelData.picture
                    checked: sheet.chosen?.key === modelData.key
                    KeyNavigation.down: tasks.itemAt(0)
                    KeyNavigation.right: whichButtons.itemAt(index + 1)
                    KeyNavigation.left: whichButtons.itemAt(index - 1)
                    onClicked: sheet.key = modelData.key
                }
            }
        }
        // The ready choices, two and two.
        Grid {
            width: parent.width
            columns: 2
            spacing: 8

            Repeater {
                id: tasks

                model: AssistantList.tasks

                delegate: BarButton {
                    required property var modelData
                    required property int index

                    objectName: "askTask-" + modelData.key
                    width: (parent.width - 8) / 2
                    text: modelData.label
                    KeyNavigation.right: index % 2 === 0 ? tasks.itemAt(index + 1) : null
                    KeyNavigation.left: index % 2 === 1 ? tasks.itemAt(index - 1) : null
                    KeyNavigation.up: index >= 2 ? tasks.itemAt(index - 2)
                                      : which.visible ? whichButtons.itemAt(0) : null
                    KeyNavigation.down: index + 2 < tasks.count ? tasks.itemAt(index + 2) : own
                    onClicked: sheet.ask(modelData.question)
                }
            }
        }
        Field {
            id: own

            inputName: "askOwn"
            width: parent.width
            height: 56
            placeholder: "Or ask something of your own"
            onAccepted: sheet.ask(own.text)
            KeyNavigation.up: tasks.itemAt(tasks.count - 1)
            KeyNavigation.down: askButton
        }
    }

    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancelButton

            objectName: "askCancel"
            text: "Cancel"
            KeyNavigation.right: askButton
            KeyNavigation.up: own
            onClicked: sheet.cancel()
        }
        BarButton {
            id: askButton

            objectName: "askButton"
            text: "Ask"
            primary: true
            enabled: own.text.trim() !== ""
            KeyNavigation.left: cancelButton
            KeyNavigation.up: own
            onClicked: sheet.ask(own.text)
        }
    }
}
