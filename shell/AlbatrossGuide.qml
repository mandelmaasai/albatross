pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The window that every guide and help text is shown in, so that they all look the same
// (docs/decisions.md, "One look for guides and help"): the tours, Welcome to Albatross,
// What's new, Getting started, About, the user guide and the keyboard shortcuts. It has
// a title, a few words, a picture placed by the layout, how far one has come, and the
// buttons. What is special to one is put inside it.
//
// It is of frosted glass: what is behind is pictured once, small, as it opens, and
// blurred by Frost. Nothing is worked out again while it is open, unless it moves. With
// Reduce transparency or High contrast it is solid, and nothing is pictured.
FocusScope {
    id: guide

    // What its parts are called, for the tests: "tour" gives tourTitle, tourNext ….
    property string names: "guide"
    property string cardName: names + "Card"
    property string title
    property string text
    // Where the picture is: "panorama" above the words, "left" beside them, "centered"
    // for the symbol alone in the middle, or "plain" for no picture.
    property string layout: "plain"
    property url picture
    property string pictureName: names + "Picture"
    // The shape of the picture above the words, as height by width, or 0 for a low one.
    property real pictureShape: 0
    // Small pictures on the large one, each on a white disc, or the logo of Albatross.
    property var symbols: []
    property bool logo: false
    // Beside the title, or above it when centered.
    property url symbol
    // How far one has come, as dots and "1 of 5"; none with 0 steps.
    property int count: 0
    property int at: 0
    // The buttons at the bottom; one without words is not there.
    property string skipText
    property string skipName: names + "Skip"
    property string backText
    property string nextText
    // The cross in the corner.
    property bool closable: true
    property string closeName: names + "Close"
    // Up from the buttons goes here.
    property Item above: null
    // What the card points at: lit, with the card beside it. Empty for the middle.
    property rect hole: Qt.rect(0, 0, 0, 0)
    property string holeName: names + "Hole"
    property real cardWidth: 640
    // How high what is inside wants to be, if it can be scrolled; else all of it is shown.
    property real bodyHeight: -1

    default property alias content: body.data
    readonly property alias bodyWidth: body.width
    readonly property alias skipButton: skip
    readonly property alias backButton: back
    readonly property alias nextButton: next
    readonly property alias closeButton: cross

    signal skipped()
    signal wentBack()
    signal wentOn()
    signal dismissed()

    readonly property bool lit: hole.width > 0
    readonly property int padding: 24
    readonly property int corner: 16
    readonly property bool buttons: skipText !== "" || backText !== "" || nextText !== ""
    // A narrow window has no room for a picture beside the words.
    readonly property bool beside: layout === "left" && card.width >= 560
    readonly property bool over: layout === "panorama"
    readonly property bool centered: layout === "centered"
    // The small picture of what is behind, and that it is being taken: until then
    // nothing is drawn, as it would be in the picture.
    property var shot: null
    property bool waiting: false

    function takeShot() {
        const under = guide.Window.contentItem
        if (Theme.solid || !under || under.width < 1) {
            opening.restart()
            return
        }
        waiting = true
        late.restart()
        const started = under.grabToImage(result => {
            if (!guide.visible)
                return
            guide.shot = result
            guide.appear()
        }, Qt.size(320, Math.max(1, Math.round(320 * under.height / under.width))))
        if (!started)
            appear()
    }

    function appear() {
        if (!waiting)
            return
        late.stop()
        waiting = false
        opening.restart()
    }

    anchors.fill: parent
    visible: false
    z: 20
    clip: true
    opacity: waiting ? 0 : 1

    onVisibleChanged: {
        if (visible) {
            takeShot()
        } else {
            late.stop()
            waiting = false
            shot = null
        }
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape && !event.isAutoRepeat)
            guide.dismissed()
        event.accepted = true
    }

    // No picture came: shown without the glass.
    Timer {
        id: late

        interval: 250
        onTriggered: guide.appear()
    }

    ParallelAnimation {
        id: opening

        NumberAnimation {
            target: backdrop
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.ms(160)
        }
        NumberAnimation {
            target: card
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.ms(200)
        }
        NumberAnimation {
            target: card
            property: "scale"
            from: 0.97
            to: 1
            duration: Theme.ms(220)
            easing.type: Easing.OutCubic
        }
    }

    Item {
        id: backdrop

        anchors.fill: parent

        // Nothing beneath is pressed or pointed at while it is there.
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onWheel: wheel => wheel.accepted = true
        }
        Rectangle {
            anchors.fill: parent
            visible: !guide.lit
            color: Theme.scrim
        }
        // The dark around the lit place: the whole window with a rounded hole in it. It
        // moves softly from one thing to the next.
        Shape {
            id: around

            property real holeX: guide.hole.x
            property real holeY: guide.hole.y
            property real holeWidth: guide.hole.width
            property real holeHeight: guide.hole.height

            objectName: guide.holeName
            anchors.fill: parent
            visible: guide.lit

            Behavior on holeX { Glide {} }
            Behavior on holeY { Glide {} }
            Behavior on holeWidth { Glide {} }
            Behavior on holeHeight { Glide {} }

            ShapePath {
                fillColor: Theme.scrim
                strokeWidth: -1
                fillRule: ShapePath.OddEvenFill

                PathRectangle {
                    width: around.width
                    height: around.height
                }
                PathRectangle {
                    x: around.holeX
                    y: around.holeY
                    width: around.holeWidth
                    height: around.holeHeight
                    radius: 14
                }
            }
        }
    }

    component Glide: NumberAnimation {
        duration: Theme.ms(220)
        easing.type: Easing.InOutCubic
    }

    Item {
        id: card

        // Below the lit place, or above it, or at the bottom of the window when it is
        // too tall for either; in the middle with nothing lit.
        readonly property real below: guide.hole.y + guide.hole.height + 16

        objectName: guide.cardName
        width: Math.min(guide.cardWidth, guide.width - 32)
        height: Math.max(guide.beside ? 280 : 0, words.y + words.height + guide.padding)
        x: !guide.lit ? (guide.width - width) / 2
                      : Math.max(16, Math.min(guide.width - width - 16,
                                              guide.hole.x + guide.hole.width / 2 - width / 2))
        y: !guide.lit ? (guide.height - height) / 2
           : below + height <= guide.height - 16 ? below
           : guide.hole.y - 16 - height >= 16 ? guide.hole.y - 16 - height
           : guide.height - height - 24

        // Only from one lit thing to the next, and not as it opens.
        Behavior on x { enabled: guide.visible && !opening.running; Glide {} }
        Behavior on y { enabled: guide.visible && !opening.running; Glide {} }
        onXChanged: glass.follow()
        onYChanged: glass.follow()

        Shadow {}

        Loader {
            id: glass

            function follow() {
                (item as Frost)?.renew()
            }

            objectName: guide.names + "Glass"
            anchors.fill: parent
            active: guide.shot !== null && !Theme.solid
            sourceComponent: Frost {
                round: false
                radius: guide.corner
                backdrop: guide.Window.contentItem
                image: guide.shot.image
            }
        }
        Rectangle {
            anchors.fill: parent
            radius: guide.corner
            color: glass.active ? Theme.frosted : Theme.page
            border.color: Theme.line
            border.width: 1
        }

        RoundPicture {
            id: painting

            // Above the words.
            readonly property real low: guide.pictureShape > 0
                    ? Math.round(Math.min((card.width - 2 * guide.padding) * guide.pictureShape, guide.height * 0.5))
                    : Math.round(Math.min(180, guide.height * 0.27))

            objectName: guide.pictureName
            visible: guide.over || guide.beside
            x: guide.padding
            y: guide.padding
            width: guide.beside ? 170 : parent.width - 2 * guide.padding
            height: guide.beside ? parent.height - 2 * guide.padding : low
            radius: 12
            // Read only while shown, and not kept afterwards.
            source: guide.visible && visible ? guide.picture : ""

            Image {
                anchors.centerIn: parent
                visible: guide.logo
                source: visible ? "images/logo.svg" : ""
                sourceSize: Qt.size(280 * Pixels.stage, 72 * Pixels.stage)
                width: Math.min(280, parent.width - 32)
                height: 72
                fillMode: Image.PreserveAspectFit
            }
            Row {
                objectName: guide.names + "Symbols"
                anchors.centerIn: parent
                spacing: 14

                Repeater {
                    model: painting.visible ? guide.symbols : []

                    delegate: Rectangle {
                        required property url modelData

                        width: 76
                        height: 76
                        radius: 38
                        color: Theme.panel

                        Image {
                            anchors.centerIn: parent
                            source: parent.modelData
                            sourceSize: Qt.size(46 * Pixels.stage, 46 * Pixels.stage)
                            width: 46
                            height: 46
                            fillMode: Image.PreserveAspectFit
                        }
                    }
                }
            }
        }

        Item {
            id: words

            readonly property real foot: guide.buttons ? next.height + 20 : 0

            x: guide.beside ? guide.padding + 170 + 24 : guide.padding
            y: guide.over ? guide.padding + painting.low + 18 : guide.padding
            width: parent.width - x - guide.padding
            height: body.y + body.height + foot

            Column {
                id: head

                // Room for the cross beside the title, when it is not on the picture.
                readonly property int spare: guide.closable && !guide.over && !guide.centered ? 40 : 0

                width: parent.width
                spacing: 8

                Row {
                    visible: guide.count > 0
                    spacing: 12

                    Text {
                        objectName: guide.names + "Count"
                        text: (guide.at + 1) + " of " + guide.count
                        color: Theme.label
                        font.pixelSize: 14
                    }
                    Row {
                        objectName: guide.names + "Dots"
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 6
                        Accessible.ignored: true

                        Repeater {
                            model: guide.count

                            delegate: Rectangle {
                                required property int index

                                width: 8
                                height: 8
                                radius: 4
                                color: index === guide.at ? Theme.accent : Theme.edge
                            }
                        }
                    }
                }
                Image {
                    visible: guide.centered && guide.symbol.toString() !== ""
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: visible ? guide.symbol : ""
                    sourceSize: Qt.size(64 * Pixels.stage, 64 * Pixels.stage)
                    width: 64
                    height: 64
                }
                Row {
                    width: parent.width
                    spacing: 14

                    Image {
                        id: small

                        visible: !guide.centered && guide.symbol.toString() !== ""
                        source: visible ? guide.symbol : ""
                        sourceSize: Qt.size(40 * Pixels.stage, 40 * Pixels.stage)
                        width: 40
                        height: 40
                    }
                    Text {
                        objectName: guide.names + "Title"
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - (small.visible ? small.width + parent.spacing : 0) - head.spare
                        horizontalAlignment: guide.centered ? Text.AlignHCenter : Text.AlignLeft
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        text: guide.title
                        color: Theme.text
                        font.pixelSize: 22
                        font.bold: true
                    }
                }
                Text {
                    objectName: guide.names + "Text"
                    visible: text !== ""
                    width: parent.width
                    horizontalAlignment: guide.centered ? Text.AlignHCenter : Text.AlignLeft
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                    text: guide.text
                    color: Theme.label
                    font.pixelSize: 17
                    lineHeight: 1.1
                }
            }
            Item {
                id: body

                y: head.height + (height > 0 ? 16 : 0)
                width: parent.width
                // What can be scrolled is no higher than there is room for in the window.
                height: guide.bodyHeight < 0 ? childrenRect.height
                                             : Math.max(60, Math.min(guide.bodyHeight, guide.height - 32 - words.y
                                                                     - head.height - 16 - words.foot - guide.padding))
            }
            BarButton {
                id: skip

                objectName: guide.skipName
                anchors.bottom: parent.bottom
                visible: text !== ""
                text: guide.skipText
                KeyNavigation.right: back.visible ? back : next
                KeyNavigation.up: guide.above
                onClicked: guide.skipped()
            }
            Row {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                spacing: 8

                BarButton {
                    id: back

                    objectName: guide.names + "Back"
                    visible: text !== ""
                    text: guide.backText
                    KeyNavigation.left: skip.visible ? skip : null
                    KeyNavigation.right: next
                    KeyNavigation.up: guide.above
                    onClicked: guide.wentBack()
                }
                BarButton {
                    id: next

                    objectName: guide.names + "Next"
                    visible: text !== ""
                    primary: true
                    text: guide.nextText
                    KeyNavigation.left: back.visible ? back : skip.visible ? skip : null
                    KeyNavigation.up: guide.above
                    onClicked: guide.wentOn()
                }
            }
        }

        // The cross: on a disc of its own, so that it is seen on a picture too. Reached
        // with the keys only where there are no buttons, which do the same.
        Rectangle {
            id: cross

            objectName: guide.closeName
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: guide.over ? 32 : 14
            visible: guide.closable
            width: 44
            height: 44
            radius: 22
            color: crossArea.containsMouse ? Theme.hover : Theme.panel
            border.color: activeFocus ? Theme.focus : Theme.line
            border.width: activeFocus ? 4 : 1
            activeFocusOnTab: !guide.buttons
            Accessible.role: Accessible.Button
            Accessible.name: "Close"
            Accessible.onPressAction: guide.dismissed()

            Keys.onPressed: event => {
                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                    if (!event.isAutoRepeat)
                        guide.dismissed()
                    event.accepted = true
                }
            }

            Text {
                anchors.centerIn: parent
                text: "✕"
                color: Theme.label
                font.pixelSize: 17
            }
            MouseArea {
                id: crossArea

                anchors.fill: parent
                hoverEnabled: true
                onClicked: guide.dismissed()
            }
        }
    }
}
