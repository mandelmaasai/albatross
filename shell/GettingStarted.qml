pragma ComponentBehavior: Bound

import QtQuick

// Getting started, under the ? of Squid and Emails: a short list of what to do first,
// where each is ticked by itself when it has been done. One with an action goes there
// when it is chosen; the others say how.
Sheet {
    id: sheet

    property string app
    // {key, text, about, done, action}: action, when it can be done from here.
    property var steps: []
    readonly property int done: steps.filter(step => step.done).length
    // Where the keys go back to: the ?.
    property Item back: null

    signal chosen(string key)

    function begin(from) {
        back = from
        visible = true
        const first = steps.findIndex(step => !step.done)
        rows.itemAt(Math.max(0, first)).forceActiveFocus()
    }

    objectName: "gettingStarted"
    title: "Getting started"
    closable: true
    closeName: "startedClose"
    panelWidth: 560
    panelHeight: 64 + list.implicitHeight + 24
    onDismissed: {
        visible = false
        back?.forceActiveFocus()
    }

    Column {
        id: list

        width: parent.width
        spacing: 8

        Text {
            objectName: "startedCount"
            text: sheet.done === sheet.steps.length ? "All done."
                                                    : sheet.done + " of " + sheet.steps.length + " done"
            color: Theme.muted
            font.pixelSize: 16
            bottomPadding: 4
        }
        Repeater {
            id: rows

            model: sheet.steps.length

            delegate: Rectangle {
                id: row

                required property int index
                readonly property var step: sheet.steps[index] ?? ({})
                readonly property bool leads: step.action === true && !step.done

                function use() {
                    if (!leads)
                        return
                    sheet.visible = false
                    sheet.chosen(step.key)
                }

                objectName: "started-" + (step.key ?? "")
                width: list.width
                height: words.height + 24
                radius: 12
                color: leads && area.containsMouse ? Theme.hover : Theme.panel
                border.color: activeFocus ? Theme.focus : Theme.line
                border.width: activeFocus ? 4 : 2
                activeFocusOnTab: true
                Accessible.role: Accessible.ListItem
                Accessible.name: (step.text ?? "") + (step.done ? ", done" : "")

                Keys.onPressed: event => {
                    switch (event.key) {
                    case Qt.Key_Up: rows.itemAt(Math.max(0, index - 1)).forceActiveFocus(); break
                    case Qt.Key_Down:
                        rows.itemAt(Math.min(rows.count - 1, index + 1)).forceActiveFocus()
                        break
                    case Qt.Key_Return:
                    case Qt.Key_Enter:
                    case Qt.Key_Space:
                        if (!event.isAutoRepeat)
                            use()
                        break
                    default: return
                    }
                    event.accepted = true
                }

                Rectangle {
                    x: 16
                    anchors.verticalCenter: parent.verticalCenter
                    width: 30
                    height: 30
                    radius: 15
                    color: row.step.done ? Theme.accent : Theme.panel
                    border.color: row.step.done ? Theme.accent : Theme.edge
                    border.width: 2

                    Text {
                        anchors.centerIn: parent
                        visible: row.step.done === true
                        text: "✓"
                        color: Theme.onDark
                        font.pixelSize: 17
                        font.bold: true
                    }
                }
                Column {
                    id: words

                    x: 62
                    width: parent.width - x - (row.leads ? 44 : 16)
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 2

                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: row.step.text ?? ""
                        color: Theme.text
                        font.pixelSize: 18
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: row.step.about ?? ""
                        color: Theme.muted
                        font.pixelSize: 15
                    }
                }
                Text {
                    visible: row.leads
                    anchors.right: parent.right
                    anchors.rightMargin: 18
                    anchors.verticalCenter: parent.verticalCenter
                    text: "→"
                    color: Theme.label
                    font.pixelSize: 22
                }
                MouseArea {
                    id: area

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        row.forceActiveFocus()
                        row.use()
                    }
                }
            }
        }
    }
}
