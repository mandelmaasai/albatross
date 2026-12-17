pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// What is met before anybody has logged in: the wordmark at the left, and a card
// at the right with a button for each profile. Enter on a profile asks for its
// password under it, and Esc goes back. A new profile is made in the same card.
Window {
    id: window

    width: 1280
    height: 720
    minimumWidth: 640
    minimumHeight: 360
    visible: true
    title: "Albatross"
    color: "#10101a"

    // "choose" a profile, give its "password", or make a "new" one.
    property string step: "choose"
    // The profile whose password is asked for.
    property var profile: null
    property string problem

    readonly property bool first: profiles.list.length === 0
    readonly property string ownerName: first ? "" : profiles.list[0].name

    // The profiles, and last of all the button for making a new one.
    readonly property var entries: profiles.list.concat([{ id: "", name: "New profile", add: true }])

    function choose() {
        problem = ""
        step = "choose"
        if (profile)
            tiles.currentIndex = Math.max(0, profiles.list.findIndex(item => item.id === profile.id))
        tiles.forceActiveFocus()
    }

    // Up and down choose between the profiles, also while a password is asked for.
    function move(direction) {
        choose()
        tiles.currentIndex = Math.max(0, Math.min(tiles.count - 1, tiles.currentIndex + direction))
    }

    // The password is asked for under the profile.
    function ask(wanted) {
        problem = ""
        profile = wanted
        step = "password"
        Qt.callLater(() => {
            const field = tiles.currentItem?.passwordField
            if (field) {
                field.text = ""
                field.forceActiveFocus()
            }
        })
    }

    function open(entry) {
        if (entry?.add)
            addNew()
        else if (entry)
            ask(entry)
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
            const field = tiles.currentItem?.passwordField
            if (field) {
                field.text = ""
                field.forceActiveFocus()
            }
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
    // Darker, so that the writing can be read.
    Rectangle {
        anchors.fill: parent
        color: "#66000000"
    }

    // The film that opens the screen, played once and without sound. It lies over the
    // picture: the albatross flies, the film goes dark, and then the picture is what is
    // left. The card below is there all the time, so nobody has to wait for it.
    property bool intro: true
    // Set when the first picture of the film has been shown.
    property bool started: false
    readonly property int filmLength: 9000
    readonly property int fadeTime: 1000

    // Over, or never begun: the film could not be played, or it took too long to start.
    function finishIntro() {
        if (!intro || fadeOut.running)
            return
        if (started)
            fadeOut.start()
        else
            intro = false
    }

    // Whatever goes wrong, the film must never be in the way of logging in.
    Timer {
        interval: 4000
        running: window.intro && !window.started
        onTriggered: window.intro = false
    }
    Timer {
        interval: window.filmLength + 6000
        running: window.intro
        onTriggered: window.intro = false
    }

    Rectangle {
        id: curtain

        anchors.fill: parent
        visible: window.intro
        // The colour of the first picture, so that nothing is seen to change.
        color: "#f9f9f9"

        NumberAnimation on opacity {
            id: fadeOut

            running: false
            from: 1
            to: 0
            duration: window.fadeTime
            onFinished: window.intro = false
        }

        // Its type is unknown here, so as not to load Qt Multimedia for nothing.
        Loader {
            id: film

            anchors.fill: parent
            active: window.intro
            source: "VideoClip.qml"
            // qmllint disable missing-property
            onLoaded: {
                item.cover = true
                item.loops = 1
                item.source = Qt.resolvedUrl("images/intro.mp4")
            }
            onStatusChanged: {
                if (status === Loader.Error)
                    window.intro = false
            }
            // qmllint enable missing-property

            Connections {
                target: film.item

                // qmllint disable missing-property
                function onPositionChanged() {
                    if (film.item.position > 0)
                        window.started = true
                }
                function onFailedChanged() {
                    if (film.item.failed)
                        window.intro = false
                }
                function onEnded() {
                    window.finishIntro()
                }
                // qmllint enable missing-property
            }
        }

        // Goes dark during the last second of the film.
        Rectangle {
            anchors.fill: parent
            color: "black"
            opacity: {
                // qmllint disable missing-property
                const at = film.item ? film.item.position : 0
                // qmllint enable missing-property
                return Math.max(0, Math.min(1, (at - (window.filmLength - window.fadeTime)) / window.fadeTime))
            }
        }
    }

    // Drawn on a 1280×720 surface that is scaled to the window, as the rest.
    Item {
        id: surface

        width: 1280
        height: 720
        anchors.centerIn: parent
        scale: Math.min(window.width / width, window.height / height)

        Keys.onEscapePressed: event => {
            if (event.isAutoRepeat)
                return
            if (window.step !== "choose" && !window.first)
                window.choose()
        }

        Column {
            x: 90
            anchors.verticalCenter: parent.verticalCenter
            spacing: 22
            // The film has the name in it at first, and white writing would not be
            // seen on it. It comes as the film gives way to the picture.
            opacity: !window.intro || fadeOut.running ? 1 : 0

            Behavior on opacity {
                NumberAnimation {
                    duration: window.fadeTime
                }
            }

            Image {
                source: "images/wordmark.png"
                width: 420
                fillMode: Image.PreserveAspectFit
                smooth: true
            }
            Text {
                text: "Private, lightweight, simple"
                color: "white"
                font.pixelSize: 24
            }
        }

        Rectangle {
            id: card

            x: parent.width - width - 70
            anchors.verticalCenter: parent.verticalCenter
            width: 470
            height: content.height + 88
            radius: 14
            color: "white"

            Column {
                id: content

                x: 40
                y: 44
                width: parent.width - 80
                spacing: 16

                Text {
                    width: parent.width
                    elide: Text.ElideRight
                    text: window.step === "new" ? (window.first ? "Create your profile" : "New profile")
                                                : "Sign in"
                    color: "#111111"
                    font.pixelSize: 36
                    font.bold: true
                }
                Text {
                    visible: window.step === "choose"
                    text: "Choose who is using Albatross."
                    color: Theme.text
                    font.pixelSize: 16
                }

                // A button for each profile. The password is asked for under it.
                ListView {
                    id: tiles

                    objectName: "profileList"
                    visible: window.step !== "new"
                    width: parent.width
                    height: Math.min(contentHeight, 430)
                    clip: true
                    spacing: 12
                    boundsBehavior: Flickable.StopAtBounds
                    activeFocusOnTab: true
                    model: window.entries

                    Keys.onPressed: event => {
                        // Return in the password field also comes this far.
                        if (window.step !== "choose")
                            return
                        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                            if (!event.isAutoRepeat)
                                window.open(window.entries[currentIndex])
                            event.accepted = true
                        }
                    }

                    delegate: Rectangle {
                        id: tile

                        required property var modelData
                        required property int index
                        readonly property bool current: ListView.isCurrentItem
                        readonly property bool asking: current && window.step === "password"
                                                       && !modelData.add
                        property alias passwordField: pw

                        objectName: modelData.add ? "addProfile" : "profile-" + modelData.name
                        width: tiles.width
                        height: 88 + (asking ? 76 : 0)
                        radius: 12
                        // The chosen profile is a little lighter.
                        color: current ? "#edf2fa" : "white"
                        border.color: current ? Theme.focus : "#d3d3d6"
                        border.width: current ? (tiles.activeFocus || asking ? 3 : 2) : 1

                        // The picture that the profile has chosen, or its first letter.
                        Avatar {
                            x: 18
                            y: 18
                            visible: !tile.modelData.add
                            size: 52
                            name: tile.modelData.name
                            picture: tile.modelData.avatar
                        }
                        Rectangle {
                            x: 18
                            y: 18
                            visible: tile.modelData.add
                            width: 52
                            height: 52
                            radius: 26
                            color: Theme.button

                            Text {
                                anchors.centerIn: parent
                                text: "+"
                                color: "white"
                                font.pixelSize: 28
                                font.bold: true
                            }
                        }
                        Text {
                            x: 88
                            y: 20
                            width: parent.width - 88 - 56
                            elide: Text.ElideRight
                            text: tile.modelData.name
                            textFormat: Text.PlainText
                            color: "#111111"
                            font.pixelSize: 19
                            font.bold: true
                        }
                        Text {
                            x: 88
                            y: 48
                            width: parent.width - 88 - 56
                            elide: Text.ElideRight
                            text: tile.modelData.add ? "Make a profile for somebody."
                                                     : "Sign in to this profile."
                            color: Theme.muted
                            font.pixelSize: 15
                        }
                        Text {
                            visible: !tile.asking
                            anchors.right: parent.right
                            anchors.rightMargin: 20
                            y: 26
                            text: "→"
                            color: Theme.label
                            font.pixelSize: 26
                        }
                        MouseArea {
                            width: parent.width
                            height: 88
                            onClicked: {
                                tiles.currentIndex = tile.index
                                tiles.forceActiveFocus()
                                window.open(tile.modelData)
                            }
                        }

                        // Where the password is written, under the profile.
                        Row {
                            visible: tile.asking
                            x: 16
                            y: 88
                            width: parent.width - 32
                            spacing: 10

                            Field {
                                id: pw

                                inputName: "loginPassword"
                                width: parent.width - 66
                                secret: true
                                placeholder: "Password"
                                onAccepted: window.logIn(tile.modelData.id, text)
                                KeyNavigation.tab: go
                                Keys.onUpPressed: window.move(-1)
                                Keys.onDownPressed: window.move(1)
                            }
                            BarButton {
                                id: go

                                objectName: "logIn"
                                implicitWidth: 56
                                primary: true
                                text: "→"
                                KeyNavigation.tab: pw
                                onClicked: window.logIn(tile.modelData.id, pw.text)
                            }
                        }
                    }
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
                    visible: window.step === "new"
                    anchors.right: parent.right
                    spacing: 8

                    BarButton {
                        id: backButton

                        objectName: "loginBack"
                        visible: !window.first
                        text: "Back"
                        Keys.onRightPressed: createButton.forceActiveFocus()
                        Keys.onUpPressed: ownerPassword.forceActiveFocus()
                        onClicked: window.choose()
                    }
                    BarButton {
                        id: createButton

                        objectName: "createProfile"
                        primary: true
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
