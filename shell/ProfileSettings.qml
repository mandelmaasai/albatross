pragma ComponentBehavior: Bound

import QtQuick
import "roles.js" as Roles

// The page in Settings about the one who is logged in. The windows that it opens
// are in SettingsView, which covers all of Settings.
Column {
    id: page

    required property Profiles profiles
    // The password was just changed.
    property bool changed: false
    // A profile was just added.
    property string added: ""
    readonly property bool full: profiles.list.length >= profiles.most

    signal pictureRequested()
    signal passwordRequested()
    signal codeRequested()
    signal addRequested()
    signal profileRequested(var profile)
    // To encrypt one's own profile.
    signal encryptRequested()

    // One's own entry in the list, and whether it is encrypted: "on", "pending" or "".
    readonly property var own: profiles.list.find(profile => profile.id === profiles.currentId) ?? ({})
    readonly property string ownEncryption: own.encryption || ""

    // Back from one of the windows, to the button that opened it.
    function focusPicture() {
        changePicture.forceActiveFocus()
    }
    function focusPassword() {
        changePassword.forceActiveFocus()
    }
    function focusCode() {
        phoneCode.forceActiveFocus()
    }
    // Once encrypted, the button is gone.
    function focusEncryption() {
        (encryptOwn.visible ? encryptOwn : changePassword).forceActiveFocus()
    }
    function focusAdd() {
        (addButton.visible ? addButton : changePassword).forceActiveFocus()
    }
    // One that is gone gives the keyboard to the button that adds.
    function focusProfile(id) {
        if (id === profiles.currentId) {
            focusEncryption()
            return
        }
        for (let i = 0; i < entries.count; ++i) {
            const entry = entries.itemAt(i)
            // qmllint disable missing-property
            if (entry.modelData.id === id) {
                entry.forceActiveFocus()
                return
            }
            // qmllint enable missing-property
        }
        focusAdd()
    }

    // Up and down among the rows and the buttons under the password.
    function move(from, forward) {
        const next = from.nextItemInFocusChain(forward)
        if (next)
            next.forceActiveFocus()
    }

    spacing: 16

    // One's own profile: the picture, and to its right what one is and how one
    // signs in. What would make it safer and is not turned on comes last, under its
    // own heading; once turned on, it moves up among the rest.
    SettingsBlock {
        id: ownBlock

        objectName: "ownBlock"
        width: parent.width
        title: "Signed in as " + page.profiles.currentName
        icon: "images/settings/profile.svg"

        Row {
            width: parent.width
            spacing: 24

            // The picture, with a small button on it that changes it.
            Item {
                width: 128
                height: 128

                Avatar {
                    objectName: "profilePicture"
                    size: 120
                    name: page.profiles.currentName
                    picture: page.profiles.currentAvatar

                    MouseArea {
                        anchors.fill: parent
                        onClicked: changePicture.clicked()
                    }
                }
                Rectangle {
                    id: changePicture

                    signal clicked()

                    objectName: "changePicture"
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    width: 44
                    height: 44
                    radius: 22
                    color: pictureArea.containsMouse ? Theme.button : Theme.accent
                    border.color: activeFocus ? Theme.focus : Theme.panel
                    border.width: activeFocus ? 4 : 3
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: "Change picture"
                    onClicked: page.pictureRequested()

                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                                || event.key === Qt.Key_Space) {
                            if (!event.isAutoRepeat)
                                changePicture.clicked()
                            event.accepted = true
                        }
                    }

                    Image {
                        anchors.centerIn: parent
                        source: "images/glyphs/camera.svg"
                        sourceSize: Qt.size(22, 22)
                    }
                    MouseArea {
                        id: pictureArea

                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            changePicture.forceActiveFocus()
                            changePicture.clicked()
                        }
                    }
                }
            }

            Item {
                id: facts

                readonly property bool codeOn: page.profiles.code
                readonly property bool encrypted: page.ownEncryption !== ""
                readonly property var order: {
                    const on = (codeOn ? ["code"] : []).concat(encrypted ? ["encryption"] : [])
                    const off = (codeOn ? [] : ["code"]).concat(encrypted ? [] : ["encryption"])
                    return ["name", "role", "password"].concat(on)
                            .concat(off.length > 0 ? ["heading"] : []).concat(off)
                }
                readonly property int rowHeight: 56
                readonly property int headingHeight: 44
                // The width of the left column.
                readonly property int labelWidth: 170

                function place(key) {
                    let y = 0
                    for (const other of order) {
                        if (other === key)
                            return y
                        y += other === "heading" ? headingHeight : rowHeight
                    }
                    return y
                }
                // A thin line above each row, but not the first or one under a heading.
                function line(key) {
                    const at = order.indexOf(key)
                    return at > 0 && order[at - 1] !== "heading"
                }

                width: parent.width - 128 - parent.spacing
                height: place("")

                component Fact: Item {
                    id: fact

                    required property string key
                    property string label
                    property string value
                    property color valueColor: Theme.text
                    default property alias extra: slot.data

                    objectName: "factRow-" + key
                    y: facts.place(key)
                    width: facts.width
                    height: facts.rowHeight

                    Rectangle {
                        visible: facts.line(fact.key)
                        width: parent.width
                        height: 1
                        color: Theme.line
                    }
                    Text {
                        width: facts.labelWidth
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideRight
                        text: fact.label
                        color: Theme.muted
                        font.pixelSize: 17
                    }
                    Row {
                        id: slot

                        x: facts.labelWidth
                        anchors.verticalCenter: parent.verticalCenter
                        // The link has room around its words already.
                        spacing: 4

                        Text {
                            objectName: "fact-" + fact.key
                            anchors.verticalCenter: parent.verticalCenter
                            visible: fact.value !== ""
                            width: Math.min(implicitWidth, facts.width - facts.labelWidth)
                            elide: Text.ElideRight
                            text: fact.value
                            textFormat: Text.PlainText
                            color: fact.valueColor
                            font.pixelSize: 17
                            font.weight: Font.Medium
                        }
                    }
                }

                Fact {
                    key: "name"
                    label: "Name"
                    value: page.profiles.currentName
                }
                Fact {
                    key: "role"
                    label: "Role"
                    value: Roles.name(page.profiles.role)
                }
                Fact {
                    key: "password"
                    label: "Password"

                    LinkButton {
                        id: changePassword

                        objectName: "changePassword"
                        text: "Change"
                        onClicked: {
                            page.changed = false
                            page.passwordRequested()
                        }
                    }
                }
                Text {
                    objectName: "securityHeading"
                    y: facts.place("heading")
                    height: facts.headingHeight
                    visible: facts.order.includes("heading")
                    verticalAlignment: Text.AlignBottom
                    bottomPadding: 6
                    text: "Security improvements"
                    color: Theme.text
                    font.pixelSize: 15
                    font.bold: true
                }
                // A code from the phone as well as the password. What it is, is told
                // in the window that sets it up.
                Fact {
                    key: "code"
                    label: "MFA"
                    value: facts.codeOn ? "On" : "Off"
                    valueColor: facts.codeOn ? Theme.ok : Theme.danger

                    LinkButton {
                        id: phoneCode

                        objectName: "phoneCode"
                        danger: facts.codeOn
                        text: facts.codeOn ? "Remove" : "Set up"
                        onClicked: {
                            page.changed = false
                            page.codeRequested()
                        }
                    }
                }
                // Encrypted cannot be undone, so then there is no button.
                Fact {
                    key: "encryption"
                    label: "Profile encryption"
                    value: page.ownEncryption === "on" ? "On"
                           : page.ownEncryption === "pending" ? "On at the next sign-in" : "Off"
                    valueColor: facts.encrypted ? Theme.ok : Theme.danger

                    LinkButton {
                        id: encryptOwn

                        objectName: "encryptOwn"
                        visible: !facts.encrypted
                        text: "Set up"
                        onClicked: page.encryptRequested()
                    }
                }
            }
        }
        Text {
            objectName: "passwordResult"
            width: parent.width
            wrapMode: Text.Wrap
            visible: page.changed
            text: "The password is changed."
            color: Theme.muted
            font.pixelSize: 15
        }
    }

    // The other profiles on this computer, for an owner, who adds more, up to the
    // most there can be.
    SettingsBlock {
        id: profileBlock

        objectName: "profileBlock"
        visible: page.profiles.owner
        width: parent.width
        title: "Profiles on this computer"
        icon: "images/settings/profiles.svg"

        // An owner presses another profile to choose what it may do, to encrypt it,
        // to give it a new password or to remove it.
        Repeater {
            id: entries

            model: page.profiles.list.filter(profile => profile.id !== page.profiles.currentId)

            delegate: Rectangle {
                id: entry

                required property var modelData
                readonly property bool pressable: page.profiles.owner
                readonly property string encryption: modelData.encryption || ""
                readonly property string role: modelData.role

                objectName: "profileEntry-" + modelData.name
                width: profileBlock.contentWidth
                height: 64
                radius: 12
                color: pressable && area.containsMouse ? Theme.hover : Theme.panel
                border.color: activeFocus ? Theme.focus : pressable ? Theme.line : "transparent"
                border.width: activeFocus ? 4 : 2
                activeFocusOnTab: pressable

                Keys.onUpPressed: page.move(entry, false)
                Keys.onDownPressed: page.move(entry, true)
                Keys.onPressed: event => {
                    if (entry.pressable && (event.key === Qt.Key_Return
                            || event.key === Qt.Key_Enter || event.key === Qt.Key_Space)) {
                        if (!event.isAutoRepeat)
                            page.profileRequested(entry.modelData)
                        event.accepted = true
                    }
                }

                Avatar {
                    x: 8
                    anchors.verticalCenter: parent.verticalCenter
                    size: 36
                    name: entry.modelData.name
                    picture: entry.modelData.avatar
                }
                Column {
                    x: 56
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - x - (entry.pressable ? 100 : 12)

                    Text {
                        width: parent.width
                        elide: Text.ElideRight
                        text: entry.modelData.name + "  ·  " + Roles.name(entry.modelData.role)
                        textFormat: Text.PlainText
                        color: Theme.text
                        font.pixelSize: 17
                    }
                    Text {
                        objectName: "encryption-" + entry.modelData.name
                        width: parent.width
                        elide: Text.ElideRight
                        text: entry.encryption === "on" ? "Encrypted"
                              : entry.encryption === "pending" ? "Encrypted at the next sign-in"
                              : "Not encrypted"
                        color: entry.encryption === "on" ? Theme.ok
                               : entry.encryption === "pending" ? Theme.muted : Theme.danger
                        font.pixelSize: 14
                    }
                }
                Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 14
                    anchors.verticalCenter: parent.verticalCenter
                    visible: entry.pressable
                    text: "Change ›"
                    color: Theme.accent
                    font.pixelSize: 15
                }
                MouseArea {
                    id: area

                    anchors.fill: parent
                    enabled: entry.pressable
                    hoverEnabled: true
                    onClicked: {
                        entry.forceActiveFocus()
                        page.profileRequested(entry.modelData)
                    }
                }
            }
        }
        Text {
            objectName: "profileCount"
            text: page.profiles.list.length + " of " + page.profiles.most + " profiles."
            color: Theme.muted
            font.pixelSize: 15
        }

        Text {
            objectName: "profilesFull"
            visible: page.profiles.owner && page.full
            width: parent.width
            wrapMode: Text.Wrap
            text: "There are " + page.profiles.most + " profiles, which is the most."
            color: Theme.muted
            font.pixelSize: 15
        }
        Text {
            objectName: "addProfileResult"
            visible: page.added !== ""
            width: parent.width
            wrapMode: Text.Wrap
            text: page.added
            textFormat: Text.PlainText
            color: Theme.muted
            font.pixelSize: 15
        }
        BarButton {
            id: addButton

            objectName: "addProfile"
            visible: page.profiles.owner && !page.full
            text: "Add a profile"
            Keys.onUpPressed: page.move(addButton, false)
            onClicked: {
                page.added = ""
                page.addRequested()
            }
        }

        Text {
            topPadding: 8
            width: parent.width
            wrapMode: Text.Wrap
            text: "Each profile has its own documents, settings, accounts and chats.\n\n"
                  + (page.profiles.system
                     ? "Each profile is a user of its own on this computer, so the others cannot read "
                       + "its files. An administrator, or anyone who takes the disk, still can."
                     : "In this prototype the password closes Albatross, not the files: they can still "
                       + "be read on the computer.")
            color: Theme.muted
            font.pixelSize: 15
        }
    }
}
