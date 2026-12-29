import QtQuick

// A button for top bars and dialogs, usable with both mouse and keyboard.
Rectangle {
    id: button

    property alias text: label.text
    // The icon of a service, shown before the text.
    property string icon: ""
    // The icon of an app, shown before the text on a white disc.
    property string picture: ""
    // A small plain picture, shown before the text as it is.
    property string symbol: ""
    property int symbolWidth: 24
    // Filled in when it is the chosen one of several.
    property bool checked: false
    // The one thing to do here: filled in from the start.
    property bool primary: false
    // Takes something away: reddish, so that it is not pressed by mistake.
    property bool danger: false
    // The keyboard or gamepad is on it, when that is kept by what holds it.
    property bool highlighted: false
    // The dark colour of its outline, and of its fill when it is primary or under the pointer:
    // Spruce Forest in the windows that ask for a password.
    property color strong: Theme.button
    // The pointer is over it.
    readonly property bool pointedAt: area.containsMouse

    signal clicked()

    implicitWidth: Math.max(110, label.implicitWidth
            + (picture !== "" ? 76 : icon !== "" ? 70 : symbol !== "" ? 46 + symbolWidth : 40))
    implicitHeight: 48
    radius: 24
    // A dark outline says that it can be pressed. It fills under the pointer,
    // turns green when it is the chosen one, and gets a thick green ring when
    // the keyboard or gamepad is on it. The one thing to do is filled in Spruce Forest.
    color: danger && (area.containsMouse || primary) ? Theme.danger
           : primary ? (area.containsMouse ? Qt.darker(Theme.accent, 1.4) : Theme.accent)
           : area.containsMouse ? button.strong
           : checked ? Theme.accentSoft : danger ? Theme.dangerSoft : Theme.panel
    border.color: activeFocus || highlighted ? Theme.focus
                  : checked || primary ? Theme.accent : danger ? Theme.danger : button.strong
    border.width: activeFocus || highlighted ? 4 : 2
    opacity: enabled ? 1 : 0.4
    activeFocusOnTab: true

    Behavior on color {
        ColorAnimation { duration: Theme.quick }
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter
                || event.key === Qt.Key_Space) {
            if (!event.isAutoRepeat)
                button.clicked()
            event.accepted = true
        }
    }

    ServiceIcon {
        anchors.right: label.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        visible: button.icon !== ""
        icon: button.icon
        size: 26
    }

    Rectangle {
        anchors.right: label.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        visible: button.picture !== ""
        width: 36
        height: 36
        radius: 18
        color: Theme.panel

        Image {
            anchors.centerIn: parent
            source: button.picture
            sourceSize: Qt.size(32, 32)
        }
    }

    Image {
        anchors.right: label.left
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        visible: button.symbol !== ""
        source: button.symbol
        sourceSize: Qt.size(button.symbolWidth, 24)
    }

    Text {
        id: label

        textFormat: Text.PlainText
        // A long text, such as a document's name on a tab, is shortened in the middle.
        width: Math.min(implicitWidth, button.width - (button.picture !== "" ? 76 : button.icon !== "" ? 70
                                                       : button.symbol !== "" ? 46 + button.symbolWidth : 40))
        elide: Text.ElideMiddle
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: button.picture !== "" ? 20
                                       : button.icon !== "" || button.symbol !== "" ? 17 : 0
        color: area.containsMouse || button.primary ? Theme.onDark
               : button.checked ? Theme.accent : button.danger ? Theme.danger : button.strong
        font.weight: Font.Medium
        font.pixelSize: 18
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
}
