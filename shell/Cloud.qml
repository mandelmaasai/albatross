pragma Singleton

import QtQuick

// The cloud drives. They live here so that a file being sent is not lost when
// Diggy is left.
QtObject {
    readonly property CloudDrive onedrive: CloudDrive { provider: "onedrive" }
    readonly property CloudDrive googledrive: CloudDrive { provider: "googledrive" }
    readonly property CloudDrive dropbox: CloudDrive { provider: "dropbox" }

    // The drive with its own view in Albatross, or null.
    function drive(key) {
        return key === "onedrive" ? onedrive : key === "googledrive" ? googledrive
               : key === "dropbox" ? dropbox : null
    }
}
