.pragma library

// The folders from the hard drive down to a folder, as {name, path}.
function crumbs(root, folder) {
    const list = [{ name: "Hard drive", path: root }]
    if (!folder.startsWith(root + "/"))
        return list
    let here = root
    for (const part of folder.substring(root.length + 1).split("/")) {
        here += "/" + part
        list.push({ name: part, path: here })
    }
    return list
}
