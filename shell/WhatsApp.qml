pragma Singleton

import QtQuick

// What is known about WhatsApp, told by the helper program. It runs while
// Albatross does, so that new messages show on the home screen.
QtObject {
    id: whatsapp

    readonly property Courier courier: Courier {
        onReceived: event => whatsapp.handle(event)
        onStopped: {
            whatsapp.state = "offline"
            whatsapp.error = "WhatsApp stopped. Open Squid again to restart it."
        }
    }
    readonly property bool available: courier.available
    // Set by Main, when WhatsApp is turned on and Albatross's own view is used.
    property bool wanted: false
    // Kept running by the window in Settings that links it, whatever else is open.
    property bool held: false
    // "off", "unlinked", "linking", "connecting", "connected" or "offline".
    property string state: "off"
    property string qr
    property string error
    // The newest first, as {id, name, last, time, unread, muted}.
    property var chats: []
    // The chat on the screen, and its messages as {id, name, text, time, mine}.
    property string openChat
    property var messages: []
    // Files of pictures and GIFs that have been fetched since the messages came,
    // and those that could not be, by message.
    property var files: ({})
    property var failed: ({})
    readonly property int unread: chats.reduce((sum, chat) =>
            sum + (chat.muted ? 0 : chat.unread ?? 0), 0)
    // Unread in each chat, by id, as last told. Null until the first list since
    // it started, which only tells what there was already.
    property var known: null

    // A chat that is not silenced has more unread than before.
    signal arrived(var chat)

    onWantedChanged: {
        courier.send({ cmd: wanted ? "start" : "stop" })
        if (!wanted) {
            state = "off"
            chats = []
            messages = []
            openChat = ""
            files = ({})
            failed = ({})
            known = null
        }
    }

    // Tells about the chats that have more unread than before.
    function tell() {
        const now = {}
        for (const chat of chats)
            now[chat.id] = chat.unread ?? 0
        const before = known
        known = now
        if (before === null)
            return
        for (const chat of chats) {
            if (!chat.muted && now[chat.id] > (before[chat.id] ?? 0))
                arrived(chat)
        }
    }

    function handle(event) {
        if (!wanted)
            return
        if (event.event === "state") {
            state = event.state
            qr = event.qr ?? ""
            error = ""
            if (state === "unlinked") {
                chats = []
                messages = []
                openChat = ""
                known = null
            }
        } else if (event.event === "chats") {
            chats = event.chats ?? []
            tell()
        } else if (event.event === "messages") {
            if (event.chat === openChat)
                messages = event.messages ?? []
        } else if (event.event === "media") {
            if (event.failed)
                failed = Object.assign({}, failed, { [event.id]: true })
            else
                files = Object.assign({}, files, { [event.id]: event.file })
        } else if (event.event === "error") {
            error = event.text
        }
    }

    // Tries again after the helper or the connection has given up.
    function resume() {
        if (wanted && state === "offline")
            courier.send({ cmd: "start" })
    }

    function link() {
        error = ""
        courier.send({ cmd: "link" })
    }

    function unlink() {
        courier.send({ cmd: "unlink" })
    }

    // Shows a chat, with a certain message if one is asked for.
    function open(chat, around) {
        if (chat !== openChat)
            messages = []
        openChat = chat
        courier.send({ cmd: "open", chat: chat, around: around ?? "" })
    }

    // Where the file of a picture or GIF is, or empty.
    function fileOf(message) {
        return files[message.id] ?? message.file ?? ""
    }

    // Asks for the file of a message in the open chat.
    function fetch(message) {
        if (openChat !== "" && message.kind && fileOf(message) === "")
            courier.send({ cmd: "fetch", chat: openChat, id: message.id })
    }

    // Tries again with what could not be fetched.
    function retry(message) {
        const left = Object.assign({}, failed)
        delete left[message.id]
        failed = left
        fetch(message)
    }

    // Sends a picture from the disk, with a text under it. False if it cannot
    // be read.
    function sendPicture(path, text) {
        if (openChat === "")
            return false
        const ready = courier.preparePicture(path)
        if (!ready.path)
            return false
        courier.send({ cmd: "sendPicture", chat: openChat, path: ready.path, thumb: ready.thumb,
                       width: ready.width, height: ready.height, text: text.trim() })
        return true
    }

    // Nothing is on the screen: what arrives now is unread.
    function close() {
        if (openChat !== "")
            courier.send({ cmd: "close" })
    }

    function send(text) {
        if (openChat !== "" && text.trim() !== "")
            courier.send({ cmd: "send", chat: openChat, text: text })
    }
}
