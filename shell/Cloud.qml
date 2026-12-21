pragma Singleton

import QtQuick

// The cloud drives. They live here so that a file being sent is not lost when
// Diggy is left.
QtObject {
    readonly property CloudDrive onedrive: CloudDrive {
        provider: "onedrive"
        onBackAsked: SigningIn.backAsked("cloud", provider)
    }
    readonly property CloudDrive googledrive: CloudDrive {
        provider: "googledrive"
        onBackAsked: SigningIn.backAsked("cloud", provider)
    }
    readonly property CloudDrive dropbox: CloudDrive {
        provider: "dropbox"
        onBackAsked: SigningIn.backAsked("cloud", provider)
    }

    // The drive with its own view in Albatross, or null.
    function drive(key) {
        return key === "onedrive" ? onedrive : key === "googledrive" ? googledrive
               : key === "dropbox" ? dropbox : null
    }
}
