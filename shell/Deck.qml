pragma Singleton

import QtQuick
import QtCore

// What is on deck: the things to deal with. They are kept on this computer, in
// ~/.config/albatross/ondeck.ini.
QtObject {
    id: deck

    readonly property Settings store: Settings {
        id: file

        location: StandardPaths.writableLocation(StandardPaths.HomeLocation)
                  + "/.config/albatross/ondeck.ini"

        property string items: "[]"
    }
    // Newest first: {id, done, kind, title, path, folder, service, address},
    // where kind is "file", "mail", "chat" or "note".
    readonly property var items: read(file.items)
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
        return items.filter(item => !item.done).slice(0, many).map(item => ({
            name: item.kind === "file" ? item.path.substring(item.path.lastIndexOf("/") + 1)
                                       : item.title,
            icon: iconOf(item), item: item }))
    }

    function iconOf(item) {
        if (item.kind === "mail")
            return "images/apps/robin.png"
        if (item.kind === "chat")
            return "images/apps/squid.svg"
        if (item.kind === "note")
            return "images/apps/ondeck.svg"
        if (item.kind === "cloud" || item.folder)
            return "images/apps/diggy.svg"
        const path = item.path.toLowerCase()
        return path.endsWith(".docx") || path.endsWith(".html") ? "images/apps/documents.svg"
               : path.endsWith(".xlsx") || path.endsWith(".csv") ? "images/apps/cells.svg"
               : "images/file.svg"
    }

    function add(item) {
        const id = Date.now() + "-" + Math.floor(Math.random() * 1000000)
        write([Object.assign({ id: id, done: false }, item)].concat(items))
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

    function setDone(id, done) {
        write(items.map(item => item.id === id ? Object.assign({}, item, { done: done }) : item))
    }

    function remove(id) {
        write(items.filter(item => item.id !== id))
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
