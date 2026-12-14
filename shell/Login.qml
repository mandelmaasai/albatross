pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// What is met before anybody has logged in: the profiles, a password, and making
// a new profile.
Window {
    id: window

    width: 1280
    height: 720
    minimumWidth: 640
    minimumHeight: 360
    visible: true
    title: "Albatross"
    color: "#5d7fb8"

    // "choose" a profile, give its "password", or make a "new" one.
    property string step: "choose"
    // The profile whose password is asked for.
    property var profile: null
    property string problem

    readonly property bool first: profiles.list.length === 0
    readonly property string ownerName: first ? "" : profiles.list[0].name

    function choose() {
        problem = ""
        step = "choose"
        tiles.currentIndex = Math.max(0, profiles.list.findIndex(item => item.id === profile?.id))
        tiles.forceActiveFocus()
    }

    function ask(wanted) {
        problem = ""
        profile = wanted
        password.text = ""
        step = "password"
        password.forceActiveFocus()
    }

    function addNew() {
        problem = ""
        newName.text = ""
        newPassword.text = ""
        repeated.text = ""
        ownerPassword.text = ""
        step = "new"
        newName.forceActiveFocus()
    }

    function logIn(id, secret) {
        if (!profiles.logIn(id, secret)) {
            problem = profiles.problem || "Wrong password."
            password.text = ""
            password.forceActiveFocus()
            return
        }
        // Ends, and Albatross starts for the one who logged in.
        Qt.exit(profiles.exitCode)
    }

    function create() {
        if (newPassword.text !== repeated.text) {
            problem = "The two passwords are not the same."
            return
        }
        const wanted = newName.text
        const secret = newPassword.text
        problem = profiles.create(wanted, secret, ownerPassword.text)
        if (problem !== "")
            return
        const made = profiles.list.find(item => item.name === wanted.trim().replace(/\s+/g, " "))
        if (made)
            logIn(made.id, secret)
    }

    Component.onCompleted: {
        // Installed, it is all there is on the screen.
        if (profiles.system)
            showFullScreen()
        if (first)
            addNew()
        else
            choose()
    }

    Profiles {
        id: profiles
    }

    Image {
        anchors.fill: parent
        source: "images/background-aurora.jpg"
        fillMode: Image.PreserveAspectCrop
    }

    // Drawn on a 1280×720 surface that is scaled to the window, as the rest.
    Item {
        width: 1280
        height: 720
        anchors.centerIn: parent
        scale: Math.min(window.width / width, window.height / height)

        // The logo's writing is dark, so it lies on light glass, as at home.
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 19
            width: 140
            height: width
            radius: width / 2
            color: "#d9f5f5f4"
            border.color: Theme.edge
            border.width: 2
        }

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 24
            source: "images/logo.svg"
            sourceSize: Qt.size(130, 130)
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 180
            width: window.step === "choose" ? 760 : 480
            height: content.height + 56
            radius: 20
            color: "#f2f5f5f4"

            Keys.onEscapePressed: {
                if (window.step !== "choose" && !window.first)
                    window.choose()
            }

            Column {
                id: content

                x: 28
                y: 28
                width: parent.width - 56
                spacing: 14

                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    text: window.step === "choose" ? "Who is using Albatross?"
                          : window.step === "password" ? window.profile?.name ?? ""
                          : window.first ? "Create your profile" : "New profile"
                    textFormat: Text.PlainText
                    color: Theme.text
                    font.pixelSize: 26
                    font.bold: true
                }

                // The profiles.
                GridView {
                    id: tiles

                    objectName: "profileList"
                    visible: window.step === "choose"
                    anchors.horizontalCenter: parent.horizontalCenter
                    // Each tile leaves a gap after it.
                    anchors.horizontalCenterOffset: 5
                    width: Math.max(1, Math.min(4, count)) * cellWidth
                    height: Math.min(2, Math.ceil(count / 4)) * cellHeight
                    cellWidth: 170
                    cellHeight: 150
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds
                    activeFocusOnTab: true
                    model: profiles.list
                    KeyNavigation.tab: addButton

                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                                || event.key === Qt.Key_Space) {
                            if (!event.isAutoRepeat && profiles.list[currentIndex])
                                window.ask(profiles.list[currentIndex])
                            event.accepted = true
                        } else if (event.key === Qt.Key_Down
                                   && currentIndex + 4 >= count) {
                            addButton.forceActiveFocus()
                            event.accepted = true
                        }
                    }

                    delegate: Rectangle {
                        id: tile

                        required property var modelData
                        required property int index

                        objectName: "profile-" + modelData.name
                        width: tiles.cellWidth - 10
                        height: tiles.cellHeight - 10
                        radius: 14
                        color: GridView.isCurrentItem && tiles.activeFocus ? Theme.accentSoft : Theme.panel
                        border.color: GridView.isCurrentItem && tiles.activeFocus ? Theme.focus : Theme.button
                        border.width: GridView.isCurrentItem && tiles.activeFocus ? 4 : 2

                        Rectangle {
                            anchors.horizontalCenter: parent.horizontalCenter
                            y: 16
                            width: 68
                            height: 68
                            radius: 34
                            color: Theme.button

                            Text {
                                anchors.centerIn: parent
                                text: tile.modelData.name.substring(0, 1).toUpperCase()
                                textFormat: Text.PlainText
                                color: Theme.onDark
                                font.pixelSize: 32
                                font.bold: true
                            }
                        }
                        Text {
                            x: 8
                            y: 98
                            width: parent.width - 16
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            text: tile.modelData.name
                            textFormat: Text.PlainText
                            color: Theme.text
                            font.pixelSize: 17
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: window.ask(tile.modelData)
                        }
                    }
                }
                BarButton {
                    id: addButton

                    objectName: "addProfile"
                    visible: window.step === "choose"
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "New profile"
                    KeyNavigation.up: tiles
                    KeyNavigation.tab: tiles
                    onClicked: window.addNew()
                }

                // One profile's password.
                Field {
                    id: password

                    inputName: "loginPassword"
                    visible: window.step === "password"
                    width: parent.width
                    secret: true
                    placeholder: "Password"
                    onAccepted: window.logIn(window.profile.id, text)
                    KeyNavigation.down: logInButton
                }

                // A new profile.
                Text {
                    visible: window.step === "new" && window.first && !profiles.system
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "What Albatross already keeps on this computer goes with this profile."
                    color: Theme.muted
                    font.pixelSize: 15
                }
                Field {
                    id: newName

                    inputName: "newName"
                    visible: window.step === "new"
                    width: parent.width
                    placeholder: "Name"
                    onAccepted: newPassword.forceActiveFocus()
                    KeyNavigation.down: newPassword
                }
                Field {
                    id: newPassword

                    inputName: "newPassword"
                    visible: window.step === "new"
                    width: parent.width
                    secret: true
                    placeholder: "Password"
                    onAccepted: repeated.forceActiveFocus()
                    KeyNavigation.up: newName
                    KeyNavigation.down: repeated
                }
                Field {
                    id: repeated

                    inputName: "repeatedPassword"
                    visible: window.step === "new"
                    width: parent.width
                    secret: true
                    placeholder: "Password once more"
                    onAccepted: window.first ? window.create() : ownerPassword.forceActiveFocus()
                    KeyNavigation.up: newPassword
                    KeyNavigation.down: window.first ? createButton : ownerPassword
                }
                Field {
                    id: ownerPassword

                    inputName: "ownerPassword"
                    visible: window.step === "new" && !window.first
                    width: parent.width
                    secret: true
                    placeholder: "Password of " + window.ownerName + ", who allows it"
                    onAccepted: window.create()
                    KeyNavigation.up: repeated
                    KeyNavigation.down: createButton
                }

                Text {
                    objectName: "loginProblem"
                    visible: window.problem !== ""
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: window.problem
                    textFormat: Text.PlainText
                    color: Theme.danger
                    font.pixelSize: 16
                }

                Row {
                    visible: window.step !== "choose"
                    anchors.right: parent.right
                    spacing: 8

                    BarButton {
                        id: backButton

                        objectName: "loginBack"
                        visible: !window.first
                        text: "Back"
                        Keys.onRightPressed: (window.step === "new" ? createButton : logInButton)
                                             .forceActiveFocus()
                        Keys.onUpPressed: (window.step === "new" ? ownerPassword : password)
                                          .forceActiveFocus()
                        onClicked: window.choose()
                    }
                    BarButton {
                        id: logInButton

                        objectName: "logIn"
                        visible: window.step === "password"
                        checked: true
                        text: "Log in"
                        Keys.onLeftPressed: backButton.forceActiveFocus()
                        Keys.onUpPressed: password.forceActiveFocus()
                        onClicked: window.logIn(window.profile.id, password.text)
                    }
                    BarButton {
                        id: createButton

                        objectName: "createProfile"
                        visible: window.step === "new"
                        checked: true
                        text: "Create"
                        Keys.onLeftPressed: {
                            if (!window.first)
                                backButton.forceActiveFocus()
                        }
                        Keys.onUpPressed: (window.first ? repeated : ownerPassword).forceActiveFocus()
                        onClicked: window.create()
                    }
                }
            }
        }
    }
}
