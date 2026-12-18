pragma ComponentBehavior: Bound

import QtQuick
import "roles.js" as Roles

// What an owner does to another profile: chooses what it may do, or removes it.
// Both need the owner's password.
Sheet {
    id: sheet

    required property Profiles profiles
    property string profileId: ""
    property string profileName: ""
    property string role: "user"
    // Asking whether it is really to be removed.
    property bool removing: false
    property string problem: ""

    // The window was closed, by Cancel, Esc or a change.
    signal closed()

    function begin(profile) {
        profileId = profile.id
        profileName = profile.name
        role = profile.role
        removing = false
        password.text = ""
        problem = ""
        visible = true
        roles.itemAt(Math.max(0, Roles.list.findIndex(entry => entry.key === role)))
             .forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    function save() {
        problem = profiles.setRole(profileId, role, password.text)
        if (problem === "")
            close()
    }

    function askToRemove() {
        removing = true
        password.text = ""
        problem = ""
        keep.forceActiveFocus()
    }

    function remove() {
        problem = profiles.remove(profileId, password.text)
        if (problem === "")
            close()
    }

    objectName: "profileSheet"
    title: removing ? "Remove " + profileName + "?" : profileName
    panelWidth: 560
    panelHeight: removing ? 320 : 500
    onDismissed: close()

    Column {
        width: parent.width
        spacing: 10

        Text {
            objectName: "removeWarning"
            visible: sheet.removing
            width: parent.width
            wrapMode: Text.Wrap
            text: "The documents, settings, accounts and chats of " + sheet.profileName
                  + " are removed for good. They cannot be put back."
            textFormat: Text.PlainText
            color: Theme.text
            font.pixelSize: 17
        }

        Repeater {
            id: roles

            model: Roles.list

            delegate: Rectangle {
                id: choice

                required property var modelData
                required property int index
                readonly property bool chosen: sheet.role === modelData.key

                function take(step) {
                    const next = roles.itemAt(index + step)
                    if (next)
                        next.forceActiveFocus()
                    else if (step > 0)
                        password.forceActiveFocus()
                }

                objectName: "role-" + modelData.key
                visible: !sheet.removing
                width: parent.width
                height: 72
                radius: 12
                color: chosen ? Theme.accentSoft : area.containsMouse ? Theme.hover : Theme.panel
                border.color: activeFocus ? Theme.focus : chosen ? Theme.accent : Theme.line
                border.width: activeFocus ? 4 : 2
                activeFocusOnTab: true

                Keys.onUpPressed: take(-1)
                Keys.onDownPressed: take(1)
                Keys.onPressed: event => {
                    if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                            || event.key === Qt.Key_Space) {
                        if (!event.isAutoRepeat)
                            sheet.role = choice.modelData.key
                        event.accepted = true
                    }
                }

                Rectangle {
                    x: 14
                    anchors.verticalCenter: parent.verticalCenter
                    width: 20
                    height: 20
                    radius: 10
                    color: Theme.panel
                    border.color: choice.chosen ? Theme.accent : Theme.button
                    border.width: 2

                    Rectangle {
                        anchors.centerIn: parent
                        visible: choice.chosen
                        width: 10
                        height: 10
                        radius: 5
                        color: Theme.accent
                    }
                }
                Column {
                    x: 48
                    width: parent.width - x - 12
                    anchors.verticalCenter: parent.verticalCenter

                    Text {
                        text: choice.modelData.name
                        color: Theme.text
                        font.pixelSize: 17
                        font.bold: true
                    }
                    Text {
                        width: parent.width
                        wrapMode: Text.Wrap
                        text: choice.modelData.about
                        color: Theme.muted
                        font.pixelSize: 13
                    }
                }
                MouseArea {
                    id: area

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        choice.forceActiveFocus()
                        sheet.role = choice.modelData.key
                    }
                }
            }
        }

        Field {
            id: password

            inputName: "approvePassword"
            width: parent.width
            secret: true
            placeholder: "Your password, to allow it"
            onAccepted: {
                if (sheet.removing)
                    removeForGood.forceActiveFocus()
                else
                    sheet.save()
            }
            Keys.onUpPressed: {
                if (!sheet.removing)
                    roles.itemAt(Roles.list.length - 1).forceActiveFocus()
            }
            Keys.onDownPressed: (sheet.removing ? keep : saveRole).forceActiveFocus()
        }
        Text {
            objectName: "profileProblem"
            visible: sheet.problem !== ""
            width: parent.width
            wrapMode: Text.Wrap
            text: sheet.problem
            textFormat: Text.PlainText
            color: Theme.danger
            font.pixelSize: 15
        }
    }

    BarButton {
        id: askRemove

        objectName: "removeProfile"
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        visible: !sheet.removing
        danger: true
        text: "Remove"
        KeyNavigation.right: cancel
        Keys.onUpPressed: password.forceActiveFocus()
        onClicked: sheet.askToRemove()
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: !sheet.removing
        spacing: 8

        BarButton {
            id: cancel

            objectName: "cancelRole"
            text: "Cancel"
            KeyNavigation.left: askRemove
            KeyNavigation.right: saveRole
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.close()
        }
        BarButton {
            id: saveRole

            objectName: "saveRole"
            checked: true
            text: "Save"
            KeyNavigation.left: cancel
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.save()
        }
    }
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        visible: sheet.removing
        spacing: 8

        BarButton {
            id: keep

            objectName: "keepProfile"
            text: "Keep"
            KeyNavigation.right: removeForGood
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.close()
        }
        BarButton {
            id: removeForGood

            objectName: "removeForGood"
            danger: true
            text: "Remove"
            KeyNavigation.left: keep
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.remove()
        }
    }
}
