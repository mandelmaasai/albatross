import QtQuick
import "languages.js" as Languages

// Add… under Settings, Regional settings: a language for spell check. Those on the
// computer are added at once. The others are downloaded from Debian's own archive,
// with the profile's password, asked for last in a step of its own, and are part of
// the computer afterwards, for every profile. A restricted profile is shown only
// those on the computer.
Sheet {
    id: sheet

    // Whether languages that are not on the computer may be downloaded.
    property bool downloads: true
    // "choose", "password" or "downloading".
    property string step: "choose"
    // The language being downloaded, as in languages.js.
    property var language: null
    property string problem: ""
    readonly property var chosen: Languages.chosen(Prefs.spellLanguages)
    // Those not in use yet, which the search matches.
    readonly property var shown: Languages.all.filter(entry => !chosen.includes(entry.code)
        && (downloads || Spelling.dictionaryFor(entry.code) !== "")
        && (search.text === "" || entry.name.toLowerCase().includes(search.text.toLowerCase())))

    // The window was closed, however that happened.
    signal closed()

    function begin() {
        step = "choose"
        language = null
        problem = ""
        search.text = ""
        Packages.listDictionaries()
        visible = true
        search.forceActiveFocus()
    }

    // Straight to the password, for a language suggested for the region.
    function download(code) {
        begin()
        pick(Languages.find(code))
    }

    function close() {
        visible = false
        password.text = ""
        closed()
    }

    // The package as Debian lists it, or null where it is not to be had.
    function packageOf(entry) {
        return Packages.dictionaries.find(found => found.id === entry.package) ?? null
    }

    function stateOf(entry) {
        if (Spelling.dictionaryFor(entry.code) !== "")
            return "On this computer"
        const found = packageOf(entry)
        if (!found)
            return Packages.available ? "Not available" : "Only in the installed Albatross"
        return "Download (" + Math.max(1, Math.round(found.size / 1e6)) + " MB)"
    }

    function add(code) {
        if (!chosen.includes(code))
            Prefs.spellLanguages = Languages.keep(chosen.concat([code]))
    }

    function pick(entry) {
        if (Spelling.dictionaryFor(entry.code) !== "") {
            add(entry.code)
            close()
            return
        }
        if (!downloads)
            return
        if (!packageOf(entry) && Packages.available && Packages.dictionaries.length > 0)
            return
        language = entry
        problem = ""
        step = "password"
        password.text = ""
        password.forceActiveFocus()
    }

    function confirm() {
        if (password.text === "" || step !== "password" || !language || !downloads)
            return
        problem = ""
        step = "downloading"
        const given = password.text
        password.text = ""
        Packages.installDictionary(language.package, given)
    }

    objectName: "spellLanguageSheet"
    title: step === "choose" ? "Add a language for spell check" : "Download " + (language?.name ?? "")
    paper: true
    panelWidth: 600
    panelHeight: 560
    onDismissed: {
        if (step !== "downloading")
            close()
    }

    Connections {
        target: Packages
        enabled: sheet.step === "downloading"

        function onFinished(id, name, icon, removed, ok) {
            if (!sheet.language || id !== sheet.language.package)
                return
            Spelling.rescan()
            if (ok && Spelling.dictionaryFor(sheet.language.code) !== "") {
                sheet.add(sheet.language.code)
                sheet.close()
                return
            }
            sheet.problem = Packages.problem || "That did not work."
            sheet.step = "password"
            password.forceActiveFocus()
        }
        function onProblemChanged() {
            // A wrong password, before anything began.
            if (Packages.problem !== "" && Packages.working === "") {
                sheet.problem = Packages.problem
                sheet.step = "password"
                password.forceActiveFocus()
            }
        }
    }

    // Choosing.
    Column {
        width: parent.width
        spacing: 12
        visible: sheet.step === "choose"

        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: "Add a language for spell check"
            color: Theme.text
            font.pixelSize: 24
            font.bold: true
        }
        Text {
            width: parent.width
            wrapMode: Text.Wrap
            text: sheet.downloads ? "Spelling is checked in every language you add."
                                  : "Spelling is checked in every language you add. These are the "
                                    + "languages on this computer; an owner can download others."
            color: Theme.muted
            font.pixelSize: 16
        }
        Field {
            id: search

            inputName: "spellLanguageSearch"
            width: parent.width
            height: 52
            placeholder: "Search languages"
            Keys.onDownPressed: list.itemAt(0)?.forceActiveFocus()
            onAccepted: {
                if (sheet.shown.length > 0)
                    sheet.pick(sheet.shown[0])
            }
        }
        Flickable {
            id: scroller

            width: parent.width
            height: 290
            clip: true
            contentHeight: rows.height
            boundsBehavior: Flickable.StopAtBounds

            Column {
                id: rows

                width: parent.width
                spacing: 4

                Text {
                    objectName: "spellLanguageNone"
                    visible: sheet.shown.length === 0
                    width: parent.width
                    wrapMode: Text.Wrap
                    text: search.text !== "" ? "No language by that name."
                                             : "No other languages on this computer."
                    color: Theme.muted
                    font.pixelSize: 16
                }

                Repeater {
                    id: list

                    model: sheet.shown

                    delegate: BarButton {
                        required property var modelData
                        required property int index

                        objectName: "spellLanguage-" + modelData.code
                        width: rows.width
                        text: modelData.flag + "  " + modelData.name + "  ·  " + sheet.stateOf(modelData)
                        onClicked: sheet.pick(modelData)
                        onActiveFocusChanged: {
                            if (!activeFocus)
                                return
                            if (y < scroller.contentY)
                                scroller.contentY = y
                            else if (y + height > scroller.contentY + scroller.height)
                                scroller.contentY = y + height - scroller.height
                        }
                        Keys.onUpPressed: index > 0 ? list.itemAt(index - 1).forceActiveFocus()
                                                    : search.forceActiveFocus()
                        Keys.onDownPressed: index + 1 < list.count ? list.itemAt(index + 1).forceActiveFocus()
                                                                   : cancel.forceActiveFocus()
                    }
                }
            }
        }
    }

    // The password, last, and then the download.
    Column {
        width: parent.width
        spacing: 16
        visible: sheet.step !== "choose"

        PasswordHeading {
            width: parent.width
            title: "Enter your password"
            text: "It is downloaded from Debian and is part of the computer afterwards, "
                  + "for every profile."
            textName: "spellLanguageDownload"
        }
        Field {
            id: password

            inputName: "spellLanguagePassword"
            width: parent.width
            height: 56
            secret: true
            showable: true
            eyeName: "spellLanguagePasswordEye"
            readOnly: sheet.step === "downloading"
            placeholder: "Your password"
            onAccepted: sheet.confirm()
            KeyNavigation.down: ok
        }
        Text {
            objectName: "spellLanguageProblem"
            width: parent.width
            wrapMode: Text.Wrap
            visible: text !== ""
            textFormat: Text.PlainText
            text: sheet.step === "downloading" ? "Downloading…" : sheet.problem
            color: sheet.step === "downloading" ? Theme.muted : Theme.danger
            font.pixelSize: 15
        }
    }

    Row {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        spacing: 8

        BarButton {
            id: cancel

            objectName: "spellLanguageCancel"
            enabled: sheet.step !== "downloading"
            text: "Cancel"
            KeyNavigation.right: ok.visible ? ok : null
            Keys.onUpPressed: sheet.step === "choose"
                              ? (list.count > 0 ? list.itemAt(list.count - 1) : search).forceActiveFocus()
                              : password.forceActiveFocus()
            onClicked: sheet.close()
        }
        BarButton {
            id: ok

            objectName: "spellLanguageOk"
            visible: sheet.step !== "choose"
            enabled: sheet.step === "password" && password.text !== ""
            primary: true
            strong: Theme.forest
            text: "Download"
            KeyNavigation.left: cancel
            Keys.onUpPressed: password.forceActiveFocus()
            onClicked: sheet.confirm()
        }
    }
}
