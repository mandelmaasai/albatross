import QtQuick

// The notice that Notices shows: a picture, a few words and a cross. A click or
// a touch goes to what it is about, the cross only takes it away, and while the
// pointer rests on it, it stays. It never takes the highlight; Ctrl+Enter opens
// it from the keyboard (see Main). It glides in from the side and fades, and
// goes the same way out.
Rectangle {
    id: card

    // What its parts are called, for the tests: there is one over other
    // programs' windows too.
    property string names: "noticeCard"
    // What is drawn: the notice shown, kept a moment longer while it goes away.
    property var notice: null
    readonly property var wanted: Notices.shown
    readonly property bool failure: notice !== null && notice.failure === true
    readonly property bool leads: notice !== null && !!notice.target
    readonly property string picture: notice?.picture ?? ""
    readonly property string icon: notice?.icon ?? ""
    readonly property real wordsX: picture !== "" || icon !== "" ? 72 : 18

    objectName: names
    visible: notice !== null
    opacity: 0
    width: 420
    height: Math.max(72, words.height + 28)
    radius: 16
    color: area.containsMouse && leads ? Theme.hover : Theme.panel
    border.color: failure ? Theme.danger : Theme.edge
    border.width: failure ? 3 : 1

    // A new one while one is shown only changes the words.
    onWantedChanged: {
        if (wanted !== null) {
            const coming = notice === null || leaving.running
            leaving.stop()
            notice = wanted
            if (coming)
                arriving.restart()
        } else if (notice !== null) {
            arriving.stop()
            leaving.restart()
        }
    }
    Component.onCompleted: {
        if (wanted !== null) {
            notice = wanted
            arriving.restart()
        }
    }

    transform: Translate {
        id: shift
    }

    ParallelAnimation {
        id: arriving

        NumberAnimation {
            target: card
            property: "opacity"
            to: 1
            duration: Theme.ms(260)
            easing.type: Easing.OutQuad
        }
        NumberAnimation {
            target: shift
            property: "x"
            from: 48
            to: 0
            duration: Theme.ms(420)
            easing.type: Easing.OutCubic
        }
    }

    SequentialAnimation {
        id: leaving

        ParallelAnimation {
            NumberAnimation {
                target: card
                property: "opacity"
                to: 0
                duration: Theme.ms(320)
                easing.type: Easing.InOutQuad
            }
            NumberAnimation {
                target: shift
                property: "x"
                to: 48
                duration: Theme.ms(380)
                easing.type: Easing.InCubic
            }
        }
        ScriptAction {
            script: card.notice = null
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        // Not while it goes away: what is below is pressed then.
        enabled: card.wanted !== null
        hoverEnabled: true
        cursorShape: card.leads ? Qt.PointingHandCursor : Qt.ArrowCursor
        onContainsMouseChanged: Notices.held = containsMouse
        onClicked: Notices.open()
    }

    Rectangle {
        x: 14
        anchors.verticalCenter: parent.verticalCenter
        visible: card.picture !== ""
        width: 44
        height: 44
        radius: 22
        color: Theme.panel

        Image {
            anchors.centerIn: parent
            source: card.picture
            sourceSize: Qt.size(88, 88)
            width: 40
            height: 40
            fillMode: Image.PreserveAspectFit
        }
    }

    ServiceIcon {
        x: 16
        anchors.verticalCenter: parent.verticalCenter
        visible: card.icon !== ""
        icon: card.icon
        size: 40
    }

    Column {
        id: words

        x: card.wordsX
        anchors.verticalCenter: parent.verticalCenter
        width: card.width - x - 52
        spacing: 2

        Text {
            objectName: card.names + "Title"
            width: parent.width
            visible: text !== ""
            text: card.notice?.title ?? ""
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: Theme.text
            font.pixelSize: 17
            font.bold: true
        }
        Text {
            objectName: card.names + "Text"
            width: parent.width
            text: card.notice?.text ?? ""
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            color: card.notice?.title ? Theme.label : Theme.text
            font.pixelSize: 16
        }
    }

    // The cross: big enough for a finger, on top of the rest.
    Rectangle {
        objectName: card.names + "Close"
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 8
        width: 36
        height: 36
        radius: 18
        color: closeArea.containsMouse ? Theme.hover : "transparent"

        Text {
            anchors.centerIn: parent
            text: "✕"
            color: Theme.muted
            font.pixelSize: 16
        }
        MouseArea {
            id: closeArea

            anchors.fill: parent
            anchors.margins: -6
            hoverEnabled: true
            onContainsMouseChanged: Notices.held = containsMouse || area.containsMouse
            onClicked: Notices.dismiss()
        }
    }
}
