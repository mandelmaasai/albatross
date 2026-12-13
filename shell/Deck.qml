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
