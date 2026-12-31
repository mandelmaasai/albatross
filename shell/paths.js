.pragma library

// The folders from the hard drive down to a folder, as {name, path}.
function crumbs(root, folder) {
    // A file fetched from a cloud drive lies in a hidden folder of its own.
    const cloud = /\/\.cloud\/([a-z]+)\//.exec(folder + "/")
    if (cloud) {
        const names = { onedrive: "OneDrive", googledrive: "Google Drive", dropbox: "Dropbox" }
        return [{ name: names[cloud[1]] ?? "Cloud drive", path: folder }]
    }
    const list = [{ name: "Computer", path: root }]
    if (!folder.startsWith(root + "/"))
        return list
    let here = root
    for (const part of folder.substring(root.length + 1).split("/")) {
        here += "/" + part
        list.push({ name: part, path: here })
    }
    return list
}

// Files that open in Cells.
function isSpreadsheet(path) {
    return /\.(xlsx|csv)$/i.test(path)
}

// The ending of an Inks document, such as ".docx", or an empty string.
function documentEnding(name) {
    const found = /\.(docx|html|txt)$/i.exec(name)
    return found ? found[0] : ""
}

function fileIcon(name) {
    return documentEnding(name) !== "" ? "images/apps/documents.svg"
            : isSpreadsheet(name) ? "images/apps/cells.svg"
            : /\.(png|jpe?g|gif|bmp|webp|svg|heic)$/i.test(name) ? "images/apps/photos.svg"
            : /\.(mp4|mkv|webm|avi|mov)$/i.test(name) ? "images/apps/video.svg"
            : /\.(mp3|wav|flac|ogg|m4a|opus)$/i.test(name) ? "images/apps/music.svg"
            : "images/file.svg"
}

// How large a file is, such as "1.2 MB".
function sizeText(bytes) {
    if (bytes < 1000)
        return bytes === 1 ? "1 byte" : bytes + " bytes"
    if (bytes < 999500)
        return Math.round(bytes / 1000) + " KB"
    return (bytes / 1e6).toFixed(1) + " MB"
}
