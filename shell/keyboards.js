.pragma library

// The keyboards to choose between under Settings, Controls: the name of the
// system's layout (XKB), what it is called here, and its letters, row by row,
// for the keyboard on the screen. The first row is the one with the numbers.
var all = [
    { code: "us", name: "English", rows: ["1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm"] },
    { code: "se", name: "Swedish", rows: ["1234567890", "qwertyuiopå", "asdfghjklöä", "zxcvbnm"] },
    { code: "no", name: "Norwegian", rows: ["1234567890", "qwertyuiopå", "asdfghjkløæ", "zxcvbnm"] },
    { code: "dk", name: "Danish", rows: ["1234567890", "qwertyuiopå", "asdfghjklæø", "zxcvbnm"] },
    { code: "fi", name: "Finnish", rows: ["1234567890", "qwertyuiopå", "asdfghjklöä", "zxcvbnm"] },
    { code: "de", name: "German", rows: ["1234567890ß", "qwertzuiopü", "asdfghjklöä", "yxcvbnm"] },
    { code: "fr", name: "French", rows: ["1234567890çà", "azertyuiop", "qsdfghjklm", "wxcvbnéè"] },
    { code: "es", name: "Spanish", rows: ["1234567890", "qwertyuiop", "asdfghjklñ", "zxcvbnm"] }
]

function find(code) {
    return all.find(entry => entry.code === code) ?? all[0]
}
