import QtQuick

// How strong a new password is, under the field where it is written: a bar in three parts
// and a word, and what is wrong when it is too weak. The judging is Debian's, by its rules
// for passwords (Profiles.rate); where Debian cannot judge, nothing is shown.
Item {
    id: meter

    required property Profiles profiles
    // What is written, and whose it is: the id of a profile, or the name of a new one.
    property string password
    property string who
    // What a test finds it by.
    property string name: "passwordMeter"
    // "weak", "fair", "strong", or empty while not known.
    property string quality: ""
    property string problem: ""
    readonly property int level: quality === "weak" ? 1 : quality === "fair" ? 2
                                 : quality === "strong" ? 3 : 0
    readonly property color shade: level === 1 ? Theme.danger : level === 2 ? Theme.caution
                                   : Theme.ok

    objectName: name
    implicitWidth: 320
    // The same room whatever it shows, so that nothing below it moves while typing.
    implicitHeight: 52

    onPasswordChanged: {
        if (password === "") {
            pause.stop()
            quality = ""
            problem = ""
        } else {
            pause.restart()
        }
    }

    // Not at every key: when the typing pauses.
    Timer {
        id: pause

        interval: 300
        onTriggered: meter.profiles.rate(meter.password, meter.who)
    }
    Connections {
        target: meter.profiles

        function onRated(password, quality, problem) {
            if (password !== meter.password)
                return
            meter.quality = quality
            meter.problem = problem
        }
    }

    Row {
        id: bar

        visible: meter.level > 0
        width: parent.width
        spacing: 6

        Repeater {
            model: 3

            Rectangle {
                required property int index

                anchors.verticalCenter: parent.verticalCenter
                width: (bar.width - word.width - bar.spacing * 3) / 3
                height: 6
                radius: 3
                color: index < meter.level ? meter.shade : Theme.line
            }
        }
        Text {
            id: word

            objectName: meter.name + "Word"
            width: 90
            horizontalAlignment: Text.AlignRight
            text: meter.level === 1 ? "Too weak" : meter.level === 2 ? "Fair" : "Strong"
            color: meter.shade
            font.pixelSize: 15
            font.bold: true
        }
    }
    Text {
        objectName: meter.name + "Problem"
        anchors.top: bar.bottom
        anchors.topMargin: 4
        width: parent.width
        visible: meter.level === 1
        wrapMode: Text.Wrap
        maximumLineCount: 2
        elide: Text.ElideRight
        textFormat: Text.PlainText
        text: meter.problem
        color: Theme.label
        font.pixelSize: 14
    }
}
