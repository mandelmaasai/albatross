import QtQuick
import QtWebView
import "address.js" as Address

// A web page inside the Albatross window. Only used by the prototype on Mac,
// with the system's own web engine. Albatross on Linux starts Firefox.
FocusScope {
    id: browser

    property alias url: view.url
    readonly property alias title: view.title
    readonly property alias loading: view.loading

    signal homeClicked()

    // Loads what is typed in the address bar.
    function go() {
        const target = Address.toUrl(address.text)
        if (target === "")
            return
        address.edited = false
        view.url = target
    }

    function showAddress() {
        if (!address.edited) {
            address.text = view.url.toString()
            address.cursorPosition = 0
        }
    }

    Component.onCompleted: address.forceActiveFocus()

    Keys.onEscapePressed: event => {
        if (!event.isAutoRepeat)
            homeButton.startClosing()
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.page

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
        }
    }

    // The white bar, as AppBar has.
    Rectangle {
        width: parent.width
        height: Theme.barHeight
        color: Theme.panel

        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 2
            color: Theme.line
        }
    }

    Row {
        id: buttons

        x: 8
        y: Math.floor((Theme.barHeight - 52) / 2)
        spacing: 8

        HomeButton {
            id: homeButton

            objectName: "homeButton"
            KeyNavigation.tab: switchButton
            KeyNavigation.backtab: address
            onClicked: browser.homeClicked()
        }
        SwitchButton {
            id: switchButton

            objectName: "switchButton"
            KeyNavigation.tab: backButton
            KeyNavigation.backtab: homeButton
            onClicked: Switching.asked()
        }
        BarButton {
            id: backButton

            anchors.verticalCenter: parent.verticalCenter
            text: "Back"
            enabled: view.canGoBack
            KeyNavigation.tab: address
            KeyNavigation.backtab: switchButton
            onClicked: view.goBack()
        }
    }

    Rectangle {
        anchors.left: buttons.right
        anchors.right: parent.right
        anchors.margins: 8
        y: 8
        height: 48
        radius: 24
        color: Theme.panel
        border.color: address.activeFocus ? Theme.focus : Theme.edge
        border.width: address.activeFocus ? 3 : 2

        TextInput {
            id: address

            // True while the user has typed something that is not loaded yet.
            property bool edited: false

            objectName: "addressBar"
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            verticalAlignment: TextInput.AlignVCenter
            clip: true
            color: Theme.text
            selectionColor: Theme.selection
            selectByMouse: true
            font.pixelSize: 17
            activeFocusOnTab: true
            inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase
            KeyNavigation.tab: homeButton
            KeyNavigation.backtab: backButton

            onTextEdited: edited = true
            onAccepted: browser.go()
            onActiveFocusChanged: {
                if (activeFocus)
                    Qt.callLater(selectAll)
            }

            // First Esc puts the address back, the next one closes.
            Keys.onEscapePressed: event => {
                if (event.isAutoRepeat)
                    return
                if (edited) {
                    edited = false
                    browser.showAddress()
                    selectAll()
                } else {
                    homeButton.startClosing()
                }
            }
        }
    }

    WebView {
        id: view

        anchors.fill: parent
        anchors.topMargin: Theme.barHeight
        onUrlChanged: browser.showAddress()
    }

    Shortcut {
        sequence: "Ctrl+L"  // Cmd+L on Mac
        enabled: browser.visible
        onActivated: {
            address.forceActiveFocus()
            address.selectAll()
        }
    }
}
