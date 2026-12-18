pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window

// What is met before anybody has logged in: the wordmark at the left, and a card
// at the right with a button for each profile. Enter on a profile asks for its
// password under it, and Esc goes back. With a code from the phone turned on it
// is two steps: the password, which gets a green mark when it is right, and then
// the code in a field of its own. The first profile is made in the same card;
// the others are added by the owner in Settings.
Window {
    id: window

    width: 1280
    height: 720
    minimumWidth: 640
    minimumHeight: 360
    visible: true
    title: "Albatross"
    color: "#10101a"

    // "choose" a profile, give its "password", or make the first one ("new").
    property string step: "choose"
    // The profile whose password is asked for.
    property var profile: null
    property string problem
    // The password has been accepted, and the code from the phone is asked for.
    property bool verified: false

    readonly property bool first: profiles.list.length === 0


    // Back to before the password.
    function startOver() {
        verified = false
        profiles.cancelLogIn()
    }

    function choose() {
        startOver()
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
        startOver()
        problem = ""
        profile = wanted
        step = "password"
        Qt.callLater(() => {
            const field = tiles.currentItem?.passwordField
            if (field) {
                field.text = ""
                tiles.currentItem.codeField.text = ""
                field.forceActiveFocus()
            }
        })
    }

    function open(entry) {
        if (entry)
            ask(entry)
    }

    // Nobody has a profile yet, so the first is made.
    function addFirst() {
        problem = ""
        newName.text = ""
        newPassword.text = ""
        repeated.text = ""
        step = "new"
        newName.forceActiveFocus()
    }

    // The first step for those with a code.
    function checkPassword(id, secret) {
        const field = tiles.currentItem?.passwordField
        if (!profiles.checkPassword(id, secret)) {
            problem = profiles.problem || "Wrong password."
            if (field) {
                field.text = ""
                field.forceActiveFocus()
            }
            return
        }
        problem = ""
        if (!profiles.codeAsked) {
            leaving.start()
            return
        }
        verified = true
        Qt.callLater(() => tiles.currentItem?.codeField.forceActiveFocus())
    }

    function logIn(id, secret, code) {
        if (!profiles.logIn(id, secret, code ?? "")) {
            problem = profiles.problem || "Wrong password."
            // A wrong code does not make the password be typed again.
            const field = verified ? tiles.currentItem?.codeField
                                   : tiles.currentItem?.passwordField
            if (field) {
                field.text = ""
                field.forceActiveFocus()
            }
            return
        }
        // The screen goes dark softly, and then Albatross starts for the one who
        // logged in.
        leaving.start()
    }

    function create() {
        if (newPassword.text !== repeated.text) {
            problem = "The two passwords are not the same."
            return
        }
        const wanted = newName.text
        const secret = newPassword.text
        problem = profiles.create(wanted, secret)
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
            addFirst()
        else
            choose()
    }

    Profiles {
        id: profiles
    }

    Image {
        id: backdrop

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
    // Without a graphics card, as in a virtual machine, Qt draws no video: the film
    // would be a white screen. Then it is not loaded at all.
    readonly property bool filming: intro
                                    && backdrop.GraphicsInfo.api !== GraphicsInfo.Unknown
                                    && backdrop.GraphicsInfo.api !== GraphicsInfo.Software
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
        visible: window.filming
        // The colour of the first picture, so that nothing is seen to change. Until the
        // film has begun there is nothing over the background, which is shown at once.
        color: window.started ? "#f9f9f9" : "transparent"

        Behavior on color {
            ColorAnimation {
                duration: 300
            }
        }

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
            active: window.filming
            opacity: window.started ? 1 : 0
            source: "VideoClip.qml"
            Behavior on opacity {
                NumberAnimation {
                    duration: 300
                }
            }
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
                // Not when it says that it plays, but when there is something to see.
                function onPicturedChanged() {
                    if (film.item.pictured)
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

    // Over everything, while the login screen gives way to Albatross.
    Rectangle {
        anchors.fill: parent
        z: 10
        color: "black"
        opacity: 0
        visible: opacity > 0

        NumberAnimation on opacity {
            id: leaving

            running: false
            to: 1
            duration: 260
            easing.type: Easing.InQuad
            onFinished: Qt.exit(profiles.exitCode)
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
            if (window.step === "password")
                window.choose()
        }

        Column {
            x: 90
            anchors.verticalCenter: parent.verticalCenter
            spacing: 22
            // The film has the name in it at first, and white writing would not be
            // seen on it. It comes as the film gives way to the picture.
            opacity: !window.intro || !window.started || fadeOut.running ? 1 : 0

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
                    text: window.step === "new" ? "Create your profile" : "Sign in"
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
                    model: profiles.list

                    Keys.onPressed: event => {
                        // Return in the password field also comes this far.
                        if (window.step !== "choose")
                            return
                        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                            if (!event.isAutoRepeat)
                                window.open(profiles.list[currentIndex])
                            event.accepted = true
                        }
                    }

                    delegate: Rectangle {
                        id: tile

                        required property var modelData
                        required property int index
                        readonly property bool current: ListView.isCurrentItem
                        readonly property bool asking: current && window.step === "password"
                        // Whether a code from the phone is asked for too.
                        readonly property bool coded: modelData.code === true
                        property alias passwordField: pw
                        property alias codeField: phoneCode

                        readonly property bool verified: asking && window.verified

                        function enter() {
                            if (!coded)
                                window.logIn(modelData.id, pw.text)
                            else if (!verified)
                                window.checkPassword(modelData.id, pw.text)
                            else if (phoneCode.text.trim() === "")
                                phoneCode.forceActiveFocus()
                            else
                                window.logIn(modelData.id, pw.text, phoneCode.text)
                        }

                        objectName: "profile-" + modelData.name
                        width: tiles.width
                        height: 88 + (asking ? (verified ? 134 : 76) : 0)
                        radius: 12
                        clip: true
                        // The chosen profile is a little lighter.
                        color: current ? "#edf2fa" : "white"
                        border.color: current ? Theme.focus : "#d3d3d6"
                        border.width: current ? (tiles.activeFocus || asking ? 3 : 2) : 1

                        // The password room opens and closes softly, and the others move
                        // with it.
                        Behavior on height {
                            NumberAnimation {
                                duration: 240
                                easing.type: Easing.OutCubic
                            }
                        }
                        Behavior on color {
                            ColorAnimation {
                                duration: 160
                            }
                        }
                        Behavior on border.width {
                            NumberAnimation {
                                duration: 120
                            }
                        }

                        // The picture that the profile has chosen, or its first letter.
                        Avatar {
                            x: 18
                            y: 18
                            size: 52
                            name: tile.modelData.name
                            picture: tile.modelData.avatar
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
                            text: "Sign in to this profile."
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
                            // Shown while it comes and goes, so that it can be written in.
                            visible: tile.asking || opacity > 0
                            opacity: tile.asking ? 1 : 0
                            x: 16
                            y: 88
                            width: parent.width - 32
                            spacing: 10

                            Behavior on opacity {
                                NumberAnimation {
                                    duration: 200
                                }
                            }

                            Field {
                                id: pw

                                inputName: "loginPassword"
                                width: parent.width - 66
                                secret: true
                                placeholder: "Password"
                                // Accepted, it is left as it is.
                                readOnly: tile.verified
                                onAccepted: tile.enter()
                                KeyNavigation.tab: tile.verified ? phoneCode : go
                                Keys.onUpPressed: window.move(-1)
                                Keys.onDownPressed: {
                                    if (tile.verified)
                                        phoneCode.forceActiveFocus()
                                    else
                                        window.move(1)
                                }
                            }
                            BarButton {
                                id: go

                                objectName: "logIn"
                                visible: !tile.verified
                                implicitWidth: 56
                                primary: true
                                text: "→"
                                KeyNavigation.tab: pw
                                onClicked: tile.enter()
                            }
                            // The password was right.
                            Rectangle {
                                objectName: "passwordRight"
                                visible: tile.verified
                                width: 56
                                height: 48
                                radius: 24
                                color: Theme.ok

                                Text {
                                    anchors.centerIn: parent
                                    text: "✓"
                                    color: Theme.onDark
                                    font.pixelSize: 26
                                    font.bold: true
                                }
                            }
                        }
                        // The second step, with an arrow of its own.
                        Row {
                            visible: tile.verified
                            x: 16
                            y: 146
                            width: parent.width - 32
                            spacing: 10

                            Field {
                                id: phoneCode

                                inputName: "loginCode"
                                width: parent.width - 66
                                placeholder: "Code from your phone"
                                onAccepted: tile.enter()
                                KeyNavigation.tab: goCode
                                Keys.onUpPressed: window.move(-1)
                                Keys.onDownPressed: window.move(1)
                            }
                            BarButton {
                                id: goCode

                                objectName: "logInCode"
                                implicitWidth: 56
                                primary: true
                                text: "→"
                                KeyNavigation.tab: phoneCode
                                onClicked: tile.enter()
                            }
                        }
                    }
                }

                // A new profile.
                Text {
                    visible: window.step === "new" && !profiles.system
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
                    onAccepted: window.create()
                    KeyNavigation.up: newPassword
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
                        id: createButton

                        objectName: "createProfile"
                        primary: true
                        text: "Create"
                        Keys.onUpPressed: repeated.forceActiveFocus()
                        onClicked: window.create()
                    }
                }
            }
        }
    }
}
