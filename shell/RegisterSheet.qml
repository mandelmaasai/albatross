import QtQuick

// Registering the profile's Android with Google, without which Google Play cannot
// sign in (docs/decisions.md, "Google Play through Waydroid"). Shown when Google
// Play is opened until it is registered, in three steps that lead on:
//   1. Android is started to make its number, with a circle going round the logo.
//   2. The number, with Copy beside it; Google's page opens in Firefox with the
//      number copied.
//   3. Done keeps which number was registered (Prefs.androidRegistered), so that it
//      is not asked again until Android has a new number, and Google Play opens.
Sheet {
    id: sheet

    // 1, 2 or 3.
    property int step: 1
    // Copy was pressed, so that the button can say so.
    property bool copied: false
    // Google's page was opened: Next is the main button then.
    property bool pageOpened: false
    // Google's page where an Android is registered, which only Google offers.
    readonly property string page: "https://www.google.com/android/uncertified"
    readonly property bool hasNumber: Android.deviceId !== ""

    // The window was closed, however that happened.
    signal closed()
    // Done was pressed: it is registered, and Google Play is to open.
    signal registered()

    function begin() {
        copied = false
        pageOpened = false
        step = hasNumber ? 2 : 1
        visible = true
        if (!hasNumber)
            Android.lookUpDeviceId()
        placeFocus()
    }

    function go(next) {
        step = next
        placeFocus()
    }

    function placeFocus() {
        if (step === 2 && !pageOpened)
            second.forceActiveFocus()
        else if (main.visible)
            main.forceActiveFocus()
        else
            first.forceActiveFocus()
    }

    function close() {
        visible = false
        closed()
    }

    objectName: "registerSheet"
    title: "Register Google Play"
    panelWidth: 600
    panelHeight: Math.max(260, words.implicitHeight + 64 + 24 + 20 + 56)
    onDismissed: close()
    // The number came: on to the step that shows it.
    onHasNumberChanged: {
        if (visible && hasNumber && step === 1)
            go(2)
    }

    // Try again comes when the number could not be had.
    Connections {
        target: Android

        function onLookingUpChanged() {
            if (sheet.visible)
                sheet.placeFocus()
        }
    }

    Column {
        id: words

        width: parent.width
        spacing: 16

        Text {
            objectName: "registerStep"
            text: "Step " + sheet.step + " of 3"
            color: Theme.label
            font.pixelSize: 14
            font.bold: true
        }
        // Step 1: the logo, with a circle going round it while Android starts.
        Item {
            width: parent.width
            height: 96
            visible: sheet.step === 1

            ProgressCircle {
                id: circle

                objectName: "registerWaiting"
                anchors.horizontalCenter: parent.horizontalCenter
                width: 96
                height: 96
                visible: Android.lookingUp
                moving: sheet.visible
            }
            Image {
                anchors.centerIn: circle
                source: "images/settings/google-play.svg"
                sourceSize: Qt.size(56, 56)
            }
        }
        Text {
            objectName: "registerExplanation"
            width: parent.width
            wrapMode: Text.Wrap
            color: Theme.label
            font.pixelSize: 16
            text: {
                if (sheet.step === 1)
                    return "Google Play works only on a computer that is registered with Google, "
                           + "once for each profile. Google links this computer to your Google "
                           + "account.\n\n"
                           + (Android.lookingUp
                              ? "Getting this computer's number. The first time takes a few minutes."
                              : sheet.hasNumber ? "This computer's number is ready."
                              : "This computer's number could not be had.")
                if (sheet.step === 2)
                    return "Press Open Google's page, sign in with your Google account, paste this "
                           + "number and press Register. Then come back here."
                return "Press Done once it is registered. Google Play starts again and opens. If it "
                       + "says that the device is not certified, wait a while: Google can take up "
                       + "to an hour."
            }
        }
        // Step 2: the number, with Copy beside it.
        Row {
            width: parent.width
            spacing: 14
            visible: sheet.step === 2

            Text {
                objectName: "androidDeviceId"
                anchors.verticalCenter: parent.verticalCenter
                text: Android.deviceId
                color: Theme.text
                font.pixelSize: 26
                font.bold: true
                font.letterSpacing: 1
            }
            BarButton {
                id: copy

                objectName: "copyDeviceId"
                anchors.verticalCenter: parent.verticalCenter
                text: sheet.copied ? "Copied" : "Copy"
                KeyNavigation.down: second
                onClicked: {
                    Android.copyDeviceId()
                    sheet.copied = true
                }
            }
        }
        // What went wrong.
        Text {
            objectName: "registerProblem"
            width: parent.width
            visible: sheet.step === 1 && !Android.lookingUp && !sheet.hasNumber && Android.problem !== ""
            wrapMode: Text.Wrap
            text: Android.problem
            color: Theme.danger
            font.pixelSize: 15
        }
    }

    // Right to left: the main button last, Later or Back first.
    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: first

            objectName: "registerLater"
            text: sheet.step === 3 ? "Back" : "Later"
            KeyNavigation.right: second.visible ? second : main.visible ? main : null
            KeyNavigation.up: copy.visible ? copy : null
            onClicked: sheet.step === 3 ? sheet.go(2) : sheet.close()
        }
        // Step 2: Google's page, the main button until it has been opened.
        BarButton {
            id: second

            objectName: "openGooglePage"
            visible: sheet.step === 2
            text: "Open Google's page"
            primary: !sheet.pageOpened
            KeyNavigation.left: first
            KeyNavigation.right: main
            KeyNavigation.up: copy
            onClicked: {
                Android.copyDeviceId()
                sheet.copied = true
                sheet.pageOpened = true
                Qt.openUrlExternally(sheet.page)
                main.forceActiveFocus()
            }
        }
        BarButton {
            id: main

            objectName: "registerMain"
            visible: sheet.step !== 1 || !Android.lookingUp
            text: sheet.step === 1 ? (sheet.hasNumber ? "Next" : "Try again")
                  : sheet.step === 2 ? "Next" : "Done"
            primary: sheet.step !== 2 || sheet.pageOpened
            KeyNavigation.left: second.visible ? second : first
            KeyNavigation.up: copy.visible ? copy : null
            onClicked: {
                if (sheet.step === 1) {
                    if (sheet.hasNumber)
                        sheet.go(2)
                    else
                        Android.lookUpDeviceId()
                } else if (sheet.step === 2) {
                    sheet.go(3)
                } else {
                    Prefs.androidRegistered = Android.deviceId
                    sheet.close()
                    sheet.registered()
                }
            }
        }
    }
}
