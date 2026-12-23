import QtQuick

// The picture that is shown for a profile on the login screen: a picture and a colour,
// or a picture from a file in Diggy.
Sheet {
    id: sheet

    required property Profiles profiles
    property string problem: ""

    // The window was closed.
    signal closed()

    function begin() {
        const now = profiles.currentAvatar
        if (now.kind === "icon") {
            chooser.glyph = now.glyph
            chooser.tint = now.tint
        }
        chooser.row = 0
        chooser.column = Math.max(0, chooser.colours.indexOf(chooser.tint))
        problem = ""
        visible = true
        chooser.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    function save() {
        problem = profiles.setAvatar(chooser.glyph, chooser.tint)
        if (problem === "")
            close()
    }

    objectName: "avatarSheet"
    title: "Profile picture"
    panelWidth: 540
    panelHeight: 560
    onDismissed: close()

    FolderModel {
        id: folder
    }

    Row {
        id: preview

        spacing: 16

        Avatar {
            objectName: "avatarPreview"
            size: 88
            name: sheet.profiles.currentName
            picture: ({ kind: "icon", glyph: chooser.glyph, tint: chooser.tint })
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(sheet.panelWidth, sheet.width - 32) - 2 * 24 - 88 - 16
            wrapMode: Text.Wrap
            text: "Choose a colour and a picture, or use a picture of your own from your files. "
                  + "It is shown when you log in."
            color: Theme.muted
            font.pixelSize: 15
        }
    }
    IconChooser {
        id: chooser

        objectName: "avatarChooser"
        anchors.top: preview.bottom
        anchors.topMargin: 20
        width: parent.width
        onLeftBelow: ownPicture.forceActiveFocus()
    }
    Text {
        objectName: "avatarProblem"
        anchors.bottom: buttons.top
        anchors.bottomMargin: 8
        width: parent.width
        visible: sheet.problem !== ""
        text: sheet.problem
        color: Theme.danger
        font.pixelSize: 15
        wrapMode: Text.Wrap
    }
    Flow {
        id: buttons

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: ownPicture

            objectName: "usePicture"
            text: "Use a picture…"
            KeyNavigation.right: remove
            Keys.onUpPressed: chooser.forceActiveFocus()
            onClicked: {
                pictures.openAt(folder.documentsPath)
                pictures.visible = true
            }
        }
        BarButton {
            id: remove

            objectName: "removeAvatar"
            visible: sheet.profiles.currentAvatar.kind !== undefined
            text: "Remove"
            KeyNavigation.left: ownPicture
            KeyNavigation.right: cancel
            Keys.onUpPressed: chooser.forceActiveFocus()
            onClicked: {
                sheet.problem = sheet.profiles.removeAvatar()
                if (sheet.problem === "")
                    sheet.close()
            }
        }
        BarButton {
            id: cancel

            objectName: "cancelAvatar"
            text: "Cancel"
            KeyNavigation.left: remove
            KeyNavigation.right: ok
            Keys.onUpPressed: chooser.forceActiveFocus()
            onClicked: sheet.close()
        }
        BarButton {
            id: ok

            objectName: "saveAvatar"
            checked: true
            text: "Save"
            KeyNavigation.left: cancel
            Keys.onUpPressed: chooser.forceActiveFocus()
            onClicked: sheet.save()
        }
    }

    ImagePicker {
        id: pictures

        objectName: "avatarPictures"
        folderModel: folder
        title: "Choose a picture"
        // A moving picture would stand still.
        filters: ["*.png", "*.jpg", "*.jpeg", "*.bmp"]
        onPicked: path => {
            sheet.problem = sheet.profiles.setAvatarPicture(path)
            pictures.visible = false
            if (sheet.problem === "")
                sheet.close()
            else
                ownPicture.forceActiveFocus()
        }
        onDismissed: {
            visible = false
            ownPicture.forceActiveFocus()
        }
    }
}
