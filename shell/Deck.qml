pragma Singleton

import QtQuick
import QtCore
import "chats.js" as Chats
import "drives.js" as Drives
import "paths.js" as Paths

// What is on deck: the things to deal with. They are kept on this computer, in
// ~/.config/albatross/ondeck.ini.
QtObject {
    id: deck

    readonly property Settings store: Settings {
        id: file

        location: StandardPaths.writableLocation(StandardPaths.HomeLocation)
                  + "/.config/albatross/ondeck.ini"

        property string items: "[]"
        property string sections: "[]"
    }
    // Newest first: {id, done, kind, title, path, folder, service, address},
    // where kind is "file", "mail", "chat" or "note". Each can also have
    // name (instead of the one it gets from where it is), due ("YYYY-MM-DD"),
    // comments, progress (0 to 100, where 100 is done) and section (the id of
    // one of the sections). Those from before progress have only "done".
    readonly property var items: read(file.items)
    // How the things can be told apart, as categories: {id, name, glyph, tint},
    // in the order they were made. (Called sections inside the program.)
    readonly property var sectionList: read(file.sections)
    // A starred or flagged mail was taken off, or ticked off, here: the mark is to be taken
    // away at the service too.
    signal letGo(string account, string ref)

    // How many are left to do.
    readonly property int count: items.filter(item => !item.done).length

    function read(text) {
        try {
            const found = JSON.parse(text)
            return Array.isArray(found) ? found : []
        } catch (error) {
            return []
        }
    }

    function write(list) {
        file.items = JSON.stringify(list)
    }

    // The newest that are left to do, for the small icons on the home screen.
    function latest(many) {
        return items.filter(item => !item.done).slice(0, many).map(item => {
            const entry = { name: titleOf(item), icon: iconOf(item), item: item }
            // A picture shows itself, so that pictures can be told apart.
            if (isPicture(item))
                entry.thumbnail = true
            // A note has a colour and a symbol of its own, not the icon of On Deck, which
            // is that of the button for all of it.
            if (item.kind === "note") {
                entry.glyph = "book"
                entry.tint = "#b8692a"
            }
            return entry
        })
    }

    function isPicture(item) {
        return item.kind === "file" && !item.folder && /\.(png|jpe?g|gif|bmp|webp)$/i.test(item.path)
    }

    // What a thing is called: the name it was given, or else what it is.
    function titleOf(item) {
        if (item.name)
            return item.name
        return item.kind === "file" ? item.path.substring(item.path.lastIndexOf("/") + 1)
                                    : item.title
    }

    // How far along it is, in per cent.
    function progressOf(item) {
        return item.progress ?? (item.done ? 100 : 0)
    }

    // The service of a mail, chat or cloud thing, which has an icon of its own.
    function serviceOf(item) {
        const list = item.kind === "mail" ? Mails.list : item.kind === "cloud" ? Drives.list : Chats.list
        return list.find(entry => entry.key === item.service)
    }

    // A picture that tells things apart: the service's own, or the picture itself,
    // or what kind of file it is.
    function iconOf(item) {
        if (item.kind === "mail" || item.kind === "chat" || item.kind === "cloud") {
            const service = serviceOf(item)
            if (service)
                return "images/services/" + service.icon
            return item.kind === "mail" ? "images/apps/email.svg"
                   : item.kind === "chat" ? "images/apps/squid.svg" : "images/apps/diggy.svg"
        }
        if (item.kind === "note")
            return "images/apps/ondeck.svg"
        if (item.folder)
            return "images/apps/files.svg"
        if (isPicture(item))
            return "file://" + item.path
        const path = item.path.toLowerCase()
        return /\.(mp3|wav|flac|ogg|m4a|opus)$/.test(path) ? "images/apps/music.svg"
               : /\.(mp4|mkv|webm|avi|mov)$/.test(path) ? "images/apps/video.svg"
               : Paths.fileIcon(path)
    }

    function add(item) {
        const id = Date.now() + "-" + Math.floor(Math.random() * 1000000)
        write([Object.assign({ id: id, done: false, progress: 0 }, item)].concat(items))
    }

    // Whether a file or folder is on deck and not yet done.
    function has(path) {
        return items.some(item => item.kind === "file" && item.path === path && !item.done)
    }

    function addFile(path, folder) {
        if (!has(path))
            add({ kind: "file", path: path, folder: folder })
    }

    function removeFile(path) {
        write(items.filter(item => !(item.kind === "file" && item.path === path)))
    }

    // Changes some of what is known about one thing. A new progress also says
    // whether it is done: 100 is, and anything else is not.
    function update(id, changes) {
        const next = Object.assign({}, changes)
        if (next.progress !== undefined) {
            next.progress = Math.max(0, Math.min(100, Math.round(next.progress)))
            next.done = next.progress >= 100
        }
        const before = items.find(item => item.id === id)
        write(items.map(item => item.id === id ? Object.assign({}, item, next) : item))
        if (before?.marked && next.done && !before.done)
            letGo(before.service, before.ref)
    }

    function setDone(id, done) {
        update(id, { progress: done ? 100 : 0 })
    }

    // The most categories there can be.
    readonly property int mostCategories: 8

    function addSection(section) {
        if (sectionList.length >= mostCategories)
            return ""
        const id = Date.now() + "-" + Math.floor(Math.random() * 1000000)
        file.sections = JSON.stringify(sectionList.concat([Object.assign({ id: id }, section)]))
        return id
    }

    function updateSection(id, changes) {
        file.sections = JSON.stringify(sectionList.map(section =>
                section.id === id ? Object.assign({}, section, changes) : section))
    }

    // What was in it is left, without a section.
    function removeSection(id) {
        file.sections = JSON.stringify(sectionList.filter(section => section.id !== id))
        write(items.map(item => item.section === id ? Object.assign({}, item, { section: "" })
                                                    : item))
    }

    // "quiet": the mark stays at the service, as when the mail is gone from there.
    function remove(id, quiet) {
        const before = items.find(item => item.id === id)
        write(items.filter(item => item.id !== id))
        if (before?.marked && !before.done && !quiet)
            letGo(before.service, before.ref)
    }

    // An email account was removed. Its marks stay at the service.
    function forgetMarked(account) {
        if (items.some(item => item.kind === "mail" && item.service === account && item.marked))
            write(items.filter(item => !(item.kind === "mail" && item.service === account
                                         && item.marked)))
    }

    // The mail that is starred or flagged at the service is on deck, marked, and no other
    // that came from there: also when it was marked in the phone or on the web page.
    // "marked" is as MailBox gives it: {ref, from, subject, date}.
    function syncMail(account, marked) {
        const refs = marked.map(mail => mail.ref)
        let list = items.filter(item => !(item.kind === "mail" && item.service === account
                                          && item.marked && !refs.includes(item.ref)))
        let changed = list.length !== items.length
        for (const mail of marked.slice().reverse()) {
            const at = list.findIndex(item => item.kind === "mail" && item.service === account
                                             && item.ref === mail.ref)
            if (at < 0) {
                list = [{ id: Date.now() + "-" + Math.floor(Math.random() * 1000000),
                          done: false, progress: 0, kind: "mail", service: account,
                          ref: mail.ref, title: mail.subject || "(no subject)",
                          marked: true }].concat(list)
                changed = true
            } else if (!list[at].marked) {
                // Put on deck before it was marked.
                list[at] = Object.assign({}, list[at], { marked: true })
                changed = true
            }
        }
        if (changed)
            write(list)
    }

    function clearDone() {
        write(items.filter(item => !item.done))
    }

    // A single mail, message or cloud file that is on deck and not yet done,
    // told by what kind it is, whose it is and its number there ("ref").
    function entry(kind, service, ref) {
        return items.find(item => item.kind === kind && item.service === service
                                  && item.ref === ref && !item.done)
    }

    // Puts it on deck, or takes it off if it is there.
    function toggle(item) {
        const found = entry(item.kind, item.service, item.ref)
        if (found)
            remove(found.id)
        else
            add(item)
    }

    // Follows a file or folder that got a new name or place, and what is in it.
    function moved(from, to) {
        const follows = item => item.kind === "file"
                && (item.path === from || item.path.startsWith(from + "/"))
        if (items.some(follows))
            write(items.map(item => follows(item)
                    ? Object.assign({}, item, { path: to + item.path.substring(from.length) })
                    : item))
    }
}
