import QtQuick

// Making a group of apps, or changing one: a name, a colour and a picture.
Sheet {
    id: sheet

    // "new" or "edit".
    property string mode: "new"
    // The names that are taken, by apps and other groups.
    property var taken: []
    property alias tint: chooser.tint
    property alias glyph: chooser.glyph
    property alias name: nameField.text
    property string problem: ""
    // What it is called when it is made and when it is changed, and what takes it
    // away. A section of On Deck uses it too.
    property string newTitle: "Make a group?"
    property string editTitle: "Change the group"
    property string removeText: "Ungroup"
    property string placeholder: "Name of the group"
    // What a test finds its parts by: "groupName", "groupOk" and so on.
    property string prefix: "group"
    property string removeName: "ungroup"

    signal chosen(string name, string glyph, string tint)
    signal ungrouped()

    function begin(newMode, name, glyph, tint) {
        mode = newMode
        nameField.text = name
        chooser.glyph = glyph || chooser.pictures[0]
        chooser.tint = tint || chooser.colours[0]
        chooser.row = 0
        chooser.column = Math.max(0, chooser.colours.indexOf(chooser.tint))
        problem = ""
        visible = true
        nameField.forceActiveFocus()
        nameField.selectAll()
    }

    function accept() {
        const wanted = nameField.text.trim()
        if (wanted === "") {
            problem = "Give it a name."
        } else if (wanted.length > 24) {
            problem = "That name is too long."
        } else if (taken.includes(wanted)) {
            problem = "There is already something with that name."
        } else {
            visible = false
            chosen(wanted, chooser.glyph, chooser.tint)
        }
    }

    // What was said is wrong no more when the name is changed.
    Connections {
        target: nameField

        function onTextChanged() {
            sheet.problem = ""
        }
    }

    objectName: prefix + "Sheet"
    title: mode === "new" ? newTitle : editTitle
    panelWidth: 520
    panelHeight: 470
    onDismissed: visible = false

    Field {
        id: nameField

        inputName: sheet.prefix + "Name"
        width: parent.width
        placeholder: sheet.placeholder
        onAccepted: sheet.accept()
        KeyNavigation.down: chooser
    }
    IconChooser {
        id: chooser

        objectName: sheet.prefix + "Chooser"
        anchors.top: nameField.bottom
        anchors.topMargin: 16
        width: parent.width
        onLeftAbove: nameField.forceActiveFocus()
        onLeftBelow: ok.forceActiveFocus()
    }
    Text {
        objectName: sheet.prefix + "Problem"
        anchors.bottom: buttons.top
        anchors.bottomMargin: 8
        width: parent.width
        visible: sheet.problem !== ""
        text: sheet.problem
        color: Theme.danger
        font.pixelSize: 15
    }
    Row {
        id: buttons

        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: ungroup

            objectName: sheet.removeName
            visible: sheet.mode === "edit"
            text: sheet.removeText
            KeyNavigation.right: cancel
            Keys.onUpPressed: chooser.forceActiveFocus()
            onClicked: {
                sheet.visible = false
                sheet.ungrouped()
            }
        }
        BarButton {
            id: cancel

            objectName: sheet.prefix + "Cancel"
            text: "Cancel"
            KeyNavigation.left: ungroup
            KeyNavigation.right: ok
            Keys.onUpPressed: chooser.forceActiveFocus()
            onClicked: sheet.visible = false
        }
        BarButton {
            id: ok

            objectName: sheet.prefix + "Ok"
            checked: true
            text: "OK"
            KeyNavigation.left: cancel
            Keys.onUpPressed: chooser.forceActiveFocus()
            onClicked: sheet.accept()
        }
    }
}
