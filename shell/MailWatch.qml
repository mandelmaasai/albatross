pragma ComponentBehavior: Bound

import QtQml
import QtQuick

// Looks for new mail every few minutes, to tell about it with a notice: in every email
// account that has its notices on. Each look is a short connection to the company's
// mail server, as when Emails is refreshed. The first look only notes what is there
// already.
Item {
    id: watch

    // How often to look, in milliseconds.
    property int every: 5 * 60 * 1000
    // How long after the start, or after a notice was turned on, to look first.
    property int first: 20 * 1000

    // Mail that was not there at the last look and is not read, the newest first,
    // as MailBox lists it: {ref, from, subject, date, unread}.
    signal arrived(string account, var mails)

    component Watcher: MailBox {
        id: box

        readonly property bool wanted: Notices.allowed(account)
        // The mail at the last look, by ref. Null before the first.
        property var known: null

        // New mail, and that it has just been turned on.
        signal fresh(var mails)
        signal begun()

        // Also when notices are off: what is starred or flagged is to be on deck.
        function look() {
            if (box.state === "ready" && !box.busy)
                box.refresh()
        }

        onFlaggedChanged: Deck.syncMail(box.account, box.flagged)

        // Signed in to again in Settings.
        readonly property Connections renewal: Connections {
            target: Mails

            function onRenewed(key) {
                if (key === box.account)
                    box.reload()
            }
        }
        // Taken off in On Deck: the star or flag goes at the service too.
        readonly property Connections release: Connections {
            target: Deck

            function onLetGo(account, ref) {
                if (account === box.account)
                    box.setFlagged(ref, false)
            }
        }

        onWantedChanged: {
            box.known = null
            if (box.wanted)
                box.begun()
        }
        onMessagesChanged: {
            if (!box.wanted)
                return
            const before = box.known
            const now = {}
            for (const mail of box.messages)
                now[mail.ref] = true
            box.known = now
            if (before === null)
                return
            const found = box.messages.filter(mail => mail.unread && !before[mail.ref])
            if (found.length > 0)
                box.fresh(found)
        }
    }

    Instantiator {
        id: boxes

        model: Mails.list
        delegate: Watcher {
            required property var modelData

            objectName: "mailWatch-" + modelData.key
            provider: modelData.service
            account: modelData.key
            onFresh: mails => watch.arrived(account, mails)
            onBegun: soon.restart()
        }
        onObjectAdded: soon.restart()
    }

    function look() {
        for (let i = 0; i < boxes.count; ++i)
            (boxes.objectAt(i) as Watcher).look()
    }

    Timer {
        id: soon

        interval: watch.first
        running: true
        onTriggered: watch.look()
    }
    Timer {
        interval: watch.every
        running: Mails.list.length > 0
        repeat: true
        onTriggered: watch.look()
    }
}
