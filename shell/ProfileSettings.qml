pragma ComponentBehavior: Bound

import QtQuick
import "roles.js" as Roles

// The page in Settings about the one who is logged in, under that one's name among
// the topics. The other profiles are under Profiles (ProfileList.qml). The windows
// that it opens are in SettingsView, which covers all of Settings.
Column {
    id: page

    required property Profiles profiles
    // The password was just changed.
    property bool changed: false

    signal pictureRequested()
    signal passwordRequested()
    signal codeRequested()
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
}
