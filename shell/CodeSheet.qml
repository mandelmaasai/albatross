pragma ComponentBehavior: Bound

import QtQuick

// Turning the code from the phone on and off, for the one who is logged in. It
// is all done here: the password, then a picture that the phone's camera reads,
// then the first code, and at last the codes to write down. Nothing is made or
// fetched anywhere else, and nothing is sent.
Sheet {
    id: sheet

    required property Profiles profiles
    // "password", "scan", "reserve" or "off".
    property string step: "password"
    property string problem: ""
    // The password given in the first step, until the window is closed.
    property string password: ""
    property var made: ({})
    property var reserve: []

    // The window was closed, by Cancel, Esc or at the end.
    signal closed()

    function begin() {
        first.text = ""
        offPassword.text = ""
        offCode.text = ""
        scanCode.text = ""
        password = ""
        made = {}
        reserve = []
        problem = ""
        step = profiles.code ? "off" : "password"
        visible = true
        ;(step === "off" ? offPassword : first).forceActiveFocus()
    }

    function close() {
        visible = false
        password = ""
        made = {}
        reserve = []
        closed()
    }

    function next() {
        const answer = profiles.startCode(first.text)
        problem = answer.problem
        if (problem !== "")
            return
        password = first.text
        made = answer
        step = "scan"
        scanCode.forceActiveFocus()
    }

    function turnOn() {
        const answer = profiles.turnCodeOn(password, made.secret, scanCode.text)
        problem = answer.problem
        if (problem !== "") {
            scanCode.text = ""
            scanCode.forceActiveFocus()
            return
        }
        reserve = answer.reserve
        step = "reserve"
        done.forceActiveFocus()
    }

    function turnOff() {
        problem = profiles.turnCodeOff(offPassword.text, offCode.text)
        if (problem === "")
            close()
        else
            offCode.text = ""
    }

    objectName: "codeSheet"
    title: step === "scan" ? "Connect your phone"
           : step === "reserve" ? "Write these down"
           : step === "off" ? "Remove the phone code" : "Phone code"
    paper: step === "password" || step === "off"
    panelWidth: step === "scan" ? 680 : step === "password" || step === "off" ? 600 : 520
    panelHeight: step === "scan" ? 480 : step === "reserve" ? 470 : step === "off" ? 400 : 500
    // Esc does not take away the codes before they are written down.
    onDismissed: {
        if (step !== "reserve")
            close()
    }

    Column {
        width: parent.width
        spacing: 12
        visible: sheet.step === "password"

        PasswordHeading {
            width: parent.width
            title: "Enter your password"
            text: "To set up a code from your phone."
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Setting up multi-factor authentication (MFA) adds a critical second layer of "
                  + "security to your profile, preventing hackers from breaking in even if they "
                  + "steal your password.\n\nWhen you sign in, you will also type a code from your "
                  + "phone. You need an authenticator app on it, such as Google Authenticator or "
                  + "Microsoft Authenticator."
            color: Theme.label
            font.pixelSize: 15
        }
        Field {
            id: first

            inputName: "codePassword"
            width: parent.width
            height: 56
            secret: true
            showable: true
            placeholder: "Your password"
            onAccepted: sheet.next()
            KeyNavigation.down: nextButton
        }
        Text {
            objectName: "codePasswordProblem"
            width: parent.width
            wrapMode: Text.Wrap
            visible: sheet.problem !== ""
            text: sheet.problem
            color: Theme.danger
            font.pixelSize: 15
        }
    }

    Row {
        width: parent.width
        spacing: 24
        visible: sheet.step === "scan"

        // Black on white, whatever the colours of Albatross are: cameras want that.
        Rectangle {
            id: paper

            objectName: "codePicture"
            readonly property var rows: sheet.made.picture ?? []
            // Whole pixels, with an empty edge of four squares.
            readonly property int unit: rows.length > 0 ? Math.floor(260 / (rows.length + 8)) : 0
            // Each run of dark squares in a row is one piece.
            readonly property var runs: {
                const found = []
                for (let y = 0; y < rows.length; ++y) {
                    const dark = /1+/g
                    let run
                    while ((run = dark.exec(rows[y])) !== null)
                        found.push({ x: run.index, y: y, length: run[0].length })
                }
                return found
            }

            width: (rows.length + 8) * unit
            height: width
            color: "white"

            Repeater {
                model: paper.runs

                delegate: Rectangle {
                    required property var modelData

                    x: (modelData.x + 4) * paper.unit
                    y: (modelData.y + 4) * paper.unit
                    width: modelData.length * paper.unit
                    height: paper.unit
                    color: "black"
                }
            }
        }
        Column {
            width: parent.width - paper.width - parent.spacing
            spacing: 10

            Text {
                width: parent.width
                wrapMode: Text.Wrap
                text: "1. Open the app on your phone.\n"
                      + "2. Add an account and choose to scan a code.\n"
                      + "3. Point the camera at the square.\n"
                      + "4. Type the six numbers that the app shows."
                color: Theme.text
                font.pixelSize: 16
            }
            Text {
                width: parent.width
                wrapMode: Text.Wrap
                text: "Cannot scan? Type this key in the app:"
                color: Theme.muted
                font.pixelSize: 14
            }
            Text {
                objectName: "codeKey"
                width: parent.width
                wrapMode: Text.Wrap
                text: sheet.made.key ?? ""
                color: Theme.text
                font.pixelSize: 16
                font.family: "monospace"
            }
            Field {
                id: scanCode

                inputName: "codeFirst"
                width: parent.width
                placeholder: "Code from your phone"
                onAccepted: sheet.turnOn()
                KeyNavigation.down: turnOnButton
            }
            Text {
                objectName: "codeScanProblem"
                width: parent.width
                wrapMode: Text.Wrap
                visible: sheet.problem !== ""
                text: sheet.problem
                color: Theme.danger
                font.pixelSize: 15
            }
        }
    }

    Column {
        width: parent.width
        spacing: 12
        visible: sheet.step === "reserve"

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Without your phone, type one of these codes instead. Each one works once. Keep "
                  + "them somewhere safe, not on this computer. They are not shown again."
            color: Theme.text
            font.pixelSize: 16
        }
        Text {
            objectName: "reserveCodes"
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            // Two groups of four are easier to copy.
            text: sheet.reserve.map(code => code.slice(0, 4) + " " + code.slice(4)).join("\n")
            color: Theme.text
            font.pixelSize: 24
            font.family: "monospace"
        }
    }

    Column {
        width: parent.width
        spacing: 12
        visible: sheet.step === "off"

        PasswordHeading {
            width: parent.width
            title: "Enter your password"
            text: "And the code from your phone. One of the codes you wrote down works too."
        }
        Field {
            id: offPassword

            inputName: "codeOffPassword"
            width: parent.width
            secret: true
            showable: true
            placeholder: "Your password"
            onAccepted: offCode.forceActiveFocus()
            KeyNavigation.down: offCode
        }
        Field {
            id: offCode

            inputName: "codeOffCode"
            width: parent.width
            placeholder: "Code from your phone"
            onAccepted: sheet.turnOff()
            KeyNavigation.up: offPassword
            KeyNavigation.down: removeButton
        }
        Text {
            objectName: "codeOffProblem"
            width: parent.width
            wrapMode: Text.Wrap
            visible: sheet.problem !== ""
            text: sheet.problem
            color: Theme.danger
            font.pixelSize: 15
        }
    }

    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        function up() {
            ;(sheet.step === "off" ? offCode : sheet.step === "scan" ? scanCode : first)
                    .forceActiveFocus()
        }

        BarButton {
            id: cancel

            objectName: "cancelCode"
            visible: sheet.step !== "reserve"
            text: "Cancel"
            KeyNavigation.right: sheet.step === "scan" ? turnOnButton
                                 : sheet.step === "off" ? removeButton : nextButton
            Keys.onUpPressed: parent.up()
            onClicked: sheet.close()
        }
        BarButton {
            id: nextButton

            objectName: "nextCode"
            visible: sheet.step === "password"
            primary: true
            strong: Theme.forest
            text: "Next"
            KeyNavigation.left: cancel
            Keys.onUpPressed: parent.up()
            onClicked: sheet.next()
        }
        BarButton {
            id: turnOnButton

            objectName: "turnCodeOn"
            visible: sheet.step === "scan"
            checked: true
            text: "Turn on"
            KeyNavigation.left: cancel
            Keys.onUpPressed: parent.up()
            onClicked: sheet.turnOn()
        }
        BarButton {
            id: removeButton

            objectName: "turnCodeOff"
            visible: sheet.step === "off"
            danger: true
            text: "Remove"
            KeyNavigation.left: cancel
            Keys.onUpPressed: parent.up()
            onClicked: sheet.turnOff()
        }
        BarButton {
            id: done

            objectName: "codeWritten"
            visible: sheet.step === "reserve"
            checked: true
            text: "I have written them down"
            onClicked: sheet.close()
        }
    }
}
