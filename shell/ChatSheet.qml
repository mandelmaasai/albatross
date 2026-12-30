pragma ComponentBehavior: Bound

import QtQuick
import "chats.js" as Chats

// Turns on a chat, from Add account under the gear in Squid: first what it is and what the company behind it
// collects, then for WhatsApp in Albatross's own view the linking with the phone, and
// last that it is ready. Nothing is turned on if it is cancelled on the way.
Sheet {
    id: sheet

    // The chat, as "key" in chats.js.
    property string key: ""
    // "about", "link" or "done".
    property string step: "about"
    // The phone has been asked to link once already, so it is not asked again by itself.
    property bool asked: false
    readonly property var chat: Chats.list.find(entry => entry.key === key) ?? null
    readonly property string name: chat?.name ?? ""
    // WhatsApp in Albatross's own view is linked here; the others are web pages, signed
    // in to in Squid.
    readonly property bool own: key === "whatsapp" && WhatsApp.available && !Prefs.whatsappWeb

    // The window was closed, however that happened.
    signal closed()

    function begin(which) {
        key = which
        step = "about"
        asked = false
        visible = true
        mainButton.forceActiveFocus()
    }

    function close() {
        WhatsApp.held = false
        visible = false
        closed()
    }

    // Gives up on the way: nothing is turned on.
    function cancel() {
        if (step === "link") {
            WhatsApp.unlink()
            Prefs[key] = false
        }
        close()
    }

    function next() {
        if (step === "done") {
            close()
            return
        }
        Prefs[key] = true
        if (!own) {
            done()
            return
        }
        step = "link"
        WhatsApp.held = true
        cancelButton.forceActiveFocus()
        consider()
    }

    function done() {
        step = "done"
        Notices.post({ source: "", icon: chat?.icon ?? "", title: name, text: "Added to Squid." })
        mainButton.forceActiveFocus()
    }

    // Goes on from what WhatsApp tells while it is linked.
    function consider() {
        if (!visible || step !== "link")
            return
        if (WhatsApp.state === "unlinked" && !asked) {
            asked = true
            WhatsApp.link()
        } else if (["connecting", "connected", "offline"].includes(WhatsApp.state)) {
            done()
        }
    }

    function tryAgain() {
        asked = true
        WhatsApp.link()
        cancelButton.forceActiveFocus()
    }

    Connections {
        target: WhatsApp

        function onStateChanged() {
            sheet.consider()
        }
    }

    objectName: "chatSheet"
    title: step === "link" ? "Link WhatsApp"
           : step === "done" ? sheet.name + " is ready" : sheet.name
    panelWidth: 600
    panelHeight: Math.max(240, words.implicitHeight + 64 + 24 + 20 + 56)
    onDismissed: step === "done" ? close() : cancel()

    Column {
        id: words

        width: parent.width
        spacing: 14

        // What it is, beside its icon.
        Row {
            width: parent.width
            spacing: 16
            visible: sheet.step !== "link"

            ServiceIcon {
                icon: sheet.chat?.icon ?? ""
                size: 48
            }
            Text {
                objectName: "chatSheetText"
                width: parent.width - 64
                anchors.verticalCenter: parent.verticalCenter
                wrapMode: Text.Wrap
                color: Theme.text
                font.pixelSize: 17
                text: {
                    if (sheet.step === "done")
                        return sheet.own ? "Linked to this computer. Your chats are in Squid."
                                         : sheet.name + " now has a tab in Squid. Sign in there "
                                           + "with your " + sheet.name + " account."
                    if (sheet.own)
                        return "Your chats and messages in Squid. Your phone stays the main device."
                    return sheet.name + " in its own tab in Squid. You sign in there with your "
                           + sheet.name + " account."
                }
            }
        }
        // A warning about WhatsApp, which does not want other apps.
        Text {
            width: parent.width
            visible: sheet.step === "about" && sheet.own
            wrapMode: Text.Wrap
            text: "WhatsApp does not allow other apps than its own, and can suspend an account "
                  + "that uses one. Messages are kept on this computer, not encrypted."
            color: Theme.label
            font.pixelSize: 16
        }
        // What the company behind it collects.
        Column {
            objectName: "chatPrivacy"
            width: parent.width
            spacing: 4
            visible: sheet.step === "about" && sheet.chat !== null

            Text {
                text: "Privacy"
                color: Theme.text
                font.pixelSize: 17
                font.bold: true
                bottomPadding: 2
            }
            Text {
                objectName: "chatCollector"
                width: parent.width
                wrapMode: Text.Wrap
                text: (sheet.chat?.company ?? "") + " collects the following:"
                color: Theme.label
                font.pixelSize: 16
            }
            Repeater {
                model: sheet.chat?.collects ?? []

                delegate: Text {
                    required property string modelData

                    width: parent.width
                    leftPadding: 8
                    wrapMode: Text.Wrap
                    text: "•  " + modelData
                    color: Theme.label
                    font.pixelSize: 16
                }
            }
        }

        // Linking: the square for the phone to read, and what to do with it.
        Row {
            width: parent.width
            spacing: 20
            visible: sheet.step === "link"

            Rectangle {
                width: 220
                height: 220
                radius: 12
                color: "white"
                border.color: Theme.line
                border.width: 2

                Image {
                    id: linkCode

                    objectName: "linkCode"
                    anchors.fill: parent
                    anchors.margins: 12
                    visible: WhatsApp.state === "linking"
                    // Only a picture that came with the message, never one from the net.
                    source: WhatsApp.qr.startsWith("data:image/") ? WhatsApp.qr : ""
                    smooth: false
                    fillMode: Image.PreserveAspectFit
                }
                Text {
                    anchors.centerIn: parent
                    visible: !linkCode.visible || linkCode.source.toString() === ""
                    text: "Getting the code…"
                    color: "#5b6270"
                    font.pixelSize: 15
                }
            }
            Column {
                width: parent.width - 240
                spacing: 12

                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: "On your phone, open WhatsApp, then Settings, Linked devices and "
                          + "Link a device. Point the camera at the square."
                    color: Theme.text
                    font.pixelSize: 17
                }
                Text {
                    objectName: "chatSheetProblem"
                    width: parent.width
                    visible: WhatsApp.error !== ""
                    wrapMode: Text.Wrap
                    text: WhatsApp.error
                    textFormat: Text.PlainText
                    color: Theme.danger
                    font.pixelSize: 16
                }
            }
        }
    }

    // Right to left: the main button last, Cancel first.
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancelButton

            objectName: "chatSheetCancel"
            visible: sheet.step !== "done"
            text: "Cancel"
            KeyNavigation.right: tryButton.visible ? tryButton : mainButton.visible ? mainButton : null
            onClicked: sheet.cancel()
        }
        BarButton {
            id: tryButton

            objectName: "chatSheetRetry"
            visible: sheet.step === "link" && sheet.asked && WhatsApp.state === "unlinked"
            primary: true
            text: "Try again"
            KeyNavigation.left: cancelButton
            onClicked: sheet.tryAgain()
        }
        BarButton {
            id: mainButton

            objectName: "chatSheetNext"
            visible: sheet.step !== "link"
            primary: true
            text: sheet.step === "done" ? "OK" : sheet.own ? "Next" : "Turn on"
            KeyNavigation.left: cancelButton.visible ? cancelButton : null
            onClicked: sheet.next()
        }
    }
}
