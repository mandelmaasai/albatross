import QtQuick

// The locked screen: the background picture blurred, the picture and name of the
// one logged in, and where the password is written. Nothing behind it can be seen
// or reached until the password is right. Installed, it lies in a window over all
// others (LockWindow.qml); elsewhere it covers Albatross's own window.
FocusScope {
    id: lock

    property var avatar: ({})
    property string name
    property url background
    // Gives what is wrong with the password, or nothing when it is right.
    property var check: null
    property string problem
    property bool typingOnScreen: false
    // The password was right: it fades away, and nothing can be done in it meanwhile.
    property bool leaving: false
    // Comes softly over what was there, and goes softly.
    property real shown: 0

    // Ready for the password, with nothing left from before.
    function begin() {
        password.text = ""
        problem = ""
        typingOnScreen = false
        password.forceActiveFocus()
    }

    function tryOpen() {
        if (password.text === "" || !check)
            return
        problem = check(password.text)
        password.text = ""
        if (problem !== "")
            password.forceActiveFocus()
    }

    objectName: "lockScreen"
    opacity: leaving ? 0 : shown
    enabled: !leaving
    Component.onCompleted: shown = 1

    Behavior on opacity {
        NumberAnimation {
            duration: 260
            easing.type: Easing.OutCubic
        }
    }

    // No key goes through to what is behind.
    Keys.onPressed: event => {
        event.accepted = true
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.night
    }
    // A picture a few dozen dots wide, drawn large and soft.
    Image {
        anchors.fill: parent
        source: lock.background
        sourceSize: Qt.size(64, 36)
        fillMode: Image.PreserveAspectCrop
        smooth: true
    }
    Rectangle {
        anchors.fill: parent
        color: Theme.scrim
    }
    // A press anywhere goes back to the password, and never through.
    MouseArea {
        anchors.fill: parent
        onClicked: password.forceActiveFocus()
    }

    // Drawn on a 1280×720 surface that is scaled to the screen, as the home screen is.
    Item {
        id: surface

        width: 1280
        height: 720
        anchors.centerIn: parent
        scale: Math.min(lock.width / width, lock.height / height)

        // Higher up and smaller while the keyboard on the screen is out under it.
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: lock.typingOnScreen ? 20 : 150
            spacing: 18

            Avatar {
                objectName: "lockAvatar"
                anchors.horizontalCenter: parent.horizontalCenter
                size: lock.typingOnScreen ? 96 : 170
                picture: lock.avatar
                name: lock.name
            }
            Text {
                objectName: "lockName"
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, 500)
                text: lock.name
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: Theme.onDark
                font.pixelSize: 28
                font.weight: Font.Medium
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 10

                Field {
                    id: password

                    inputName: "lockPassword"
                    width: 320
                    secret: true
                    placeholder: "Password"
                    onAccepted: lock.tryOpen()
                    KeyNavigation.tab: go
                    KeyNavigation.right: go
                    Keys.onLeftPressed: keyboardButton.forceActiveFocus()
                    Keys.onDownPressed: keyboardButton.forceActiveFocus()
                }
                BarButton {
                    id: go

                    objectName: "unlock"
                    implicitWidth: 56
                    primary: true
                    text: "→"
                    KeyNavigation.tab: keyboardButton
                    KeyNavigation.left: password
                    onClicked: lock.tryOpen()
                }
            }
            Text {
                objectName: "lockProblem"
                anchors.horizontalCenter: parent.horizontalCenter
                visible: lock.problem !== ""
                text: lock.problem
                textFormat: Text.PlainText
                color: Theme.onDark
                font.pixelSize: 17
                font.weight: Font.Medium
            }
        }

        // The keyboard on the screen, for a finger, and its button.
        FocusScope {
            id: keyboardButton

            objectName: "lockKeyboardButton"
            x: 24
            y: parent.height - height - 24
            width: 64
            height: 64

            function toggle() {
                lock.typingOnScreen = !lock.typingOnScreen
                if (lock.typingOnScreen)
                    board.begin()
                else
                    password.forceActiveFocus()
            }

            Keys.onPressed: event => {
                switch (event.key) {
                case Qt.Key_Return:
                case Qt.Key_Enter:
                case Qt.Key_Space:
                    if (!event.isAutoRepeat)
                        toggle()
                    break
                case Qt.Key_Up:
                    if (lock.typingOnScreen)
                        board.begin()
                    else
                        password.forceActiveFocus()
                    break
                case Qt.Key_Right:
                case Qt.Key_Tab:
                case Qt.Key_Escape:
                    if (!event.isAutoRepeat)
                        password.forceActiveFocus()
                    break
                default: return
                }
                event.accepted = true
            }

            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: Theme.panel
                border.color: keyboardButton.activeFocus ? Theme.focus : Theme.edge
                border.width: keyboardButton.activeFocus ? 4 : 1
            }
            Image {
                anchors.centerIn: parent
                source: "images/keyboard.svg"
                sourceSize: Qt.size(68, 68)
                width: 34
                height: 34
            }
            MouseArea {
                anchors.fill: parent
                onClicked: keyboardButton.toggle()
            }
        }

        ScreenKeyboard {
            id: board

            objectName: "lockKeyboard"
            touchChoice: false
            visible: lock.typingOnScreen
            layout: Keyboards.computer
            room: 1000
            width: implicitWidth
            height: implicitHeight
            anchors.horizontalCenter: parent.horizontalCenter
            y: keyboardButton.y - height - 8
            onTyped: text => password.insert(text)
            onErased: password.erase()
            onEntered: lock.tryOpen()
            onClosed: {
                lock.typingOnScreen = false
                password.forceActiveFocus()
            }
            onLeftUpwards: password.forceActiveFocus()
        }
    }
}
