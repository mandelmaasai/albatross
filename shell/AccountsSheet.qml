pragma ComponentBehavior: Bound

import QtQuick

// The accounts of an app, from the gear in its corner, so that one stays in the app
// (decisions.md, "Accounts in the apps"). "add" lists what can be added, and a press
// on one goes on with it; "manage" lists what has been added, each with a button
// that takes it away, or one that leads to more, as for an email account.
Sheet {
    id: sheet

    // "add" or "manage".
    property string mode: "add"
    // {key, name, icon, detail, tag}: what can be added, or what has been. The rows are
    // named by tag, or else by key, as "account-whatsapp".
    property var entries: []
    // Said when there is nothing in the list.
    property string emptyText
    // Said under the list.
    property string note
    // The button on each row in "manage".
    property string actionText: "Remove"
    property bool actionDanger: true

    // One in the list of "add" was chosen.
    signal picked(string key)
    // The button on a row of "manage" was pressed.
    signal acted(string key)
    signal closed()

    function begin(which) {
        mode = which
        visible = true
        focusRow(0)
    }

    function close() {
        visible = false
        closed()
    }

    // The keys to the row at index, or to the sheet when there is none.
    function focusRow(index) {
        const row = rows.itemAt(Math.max(0, Math.min(index, rows.count - 1)))
        // qmllint disable missing-property
        if (row)
            row.take()
        // qmllint enable missing-property
        else
            sheet.forceActiveFocus()
    }

    objectName: "accountsSheet"
    title: mode === "add" ? "Add account" : "Accounts"
    closable: true
    panelWidth: 560
    panelHeight: Math.min(560, 96 + list.implicitHeight + (noteText.visible ? noteText.implicitHeight + 16 : 0))
    onDismissed: close()

    Flickable {
        id: scroller

        width: parent.width
        height: parent.height - (noteText.visible ? noteText.implicitHeight + 16 : 0)
        contentHeight: list.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: list

            width: parent.width
            spacing: 10

            Text {
                objectName: "accountsEmpty"
                width: parent.width
                visible: sheet.entries.length === 0
                wrapMode: Text.Wrap
                text: sheet.emptyText
                color: Theme.muted
                font.pixelSize: 17
            }

            Repeater {
                id: rows

                model: sheet.entries

                delegate: Item {
                    id: row

                    required property var modelData
                    required property int index
                    readonly property Item button: sheet.mode === "add" ? addButton : actionButton

                    function take() {
                        button.forceActiveFocus()
                    }

                    // The one with the keys is kept in view.
                    function reveal() {
                        const top = row.y
                        const bottom = row.y + row.height
                        if (top < scroller.contentY)
                            scroller.contentY = top
                        else if (bottom > scroller.contentY + scroller.height)
                            scroller.contentY = bottom - scroller.height
                    }

                    readonly property string tag: modelData.tag ?? modelData.key

                    objectName: "account-" + tag
                    width: list.width
                    height: sheet.mode === "add" ? 52 : 72

                    Keys.onUpPressed: sheet.focusRow(index - 1)
                    Keys.onDownPressed: sheet.focusRow(index + 1)

                    // Adding: the whole row is the button.
                    BarButton {
                        id: addButton

                        objectName: "addAccount-" + row.tag
                        visible: sheet.mode === "add"
                        width: parent.width
                        icon: row.modelData.icon ?? ""
                        text: row.modelData.name
                        onActiveFocusChanged: if (activeFocus) row.reveal()
                        onClicked: sheet.picked(row.modelData.key)
                    }

                    // Added: what it is, and the button at the right.
                    Rectangle {
                        anchors.fill: parent
                        visible: sheet.mode === "manage"
                        radius: 12
                        color: Theme.panel
                        border.color: Theme.line
                        border.width: 2

                        ServiceIcon {
                            x: 12
                            anchors.verticalCenter: parent.verticalCenter
                            icon: row.modelData.icon ?? ""
                            size: 32
                        }
                        Column {
                            x: 56
                            anchors.verticalCenter: parent.verticalCenter
                            width: actionButton.x - x - 12

                            Text {
                                width: parent.width
                                elide: Text.ElideRight
                                text: row.modelData.name
                                textFormat: Text.PlainText
                                color: Theme.text
                                font.pixelSize: 18
                            }
                            Text {
                                width: parent.width
                                visible: text !== ""
                                elide: Text.ElideRight
                                text: row.modelData.detail ?? ""
                                textFormat: Text.PlainText
                                color: Theme.muted
                                font.pixelSize: 15
                            }
                        }
                        BarButton {
                            id: actionButton

                            objectName: "accountAction-" + row.tag
                            anchors.right: parent.right
                            anchors.rightMargin: 12
                            anchors.verticalCenter: parent.verticalCenter
                            enabled: sheet.mode === "manage"
                            danger: sheet.actionDanger
                            text: sheet.actionText
                            onActiveFocusChanged: if (activeFocus) row.reveal()
                            onClicked: sheet.acted(row.modelData.key)
                        }
                    }
                }
            }
        }
    }
    Text {
        id: noteText

        objectName: "accountsNote"
        anchors.bottom: parent.bottom
        width: parent.width
        visible: sheet.note !== ""
        wrapMode: Text.Wrap
        text: sheet.note
        color: Theme.muted
        font.pixelSize: 15
    }
}
