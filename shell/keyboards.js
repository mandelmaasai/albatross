.pragma library

// The keyboards to choose between under Settings, Devices: the name of the
// system's layout (XKB), the flag of its country, what it is called here, and its letters, row by row,
// for the keyboard on the screen. The first row is the one with the numbers.
var all = [
    { code: "us", flag: "🇺🇸", name: "English", rows: ["1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm"] },
    { code: "se", flag: "🇸🇪", name: "Swedish", rows: ["1234567890", "qwertyuiopå", "asdfghjklöä", "zxcvbnm"] },
    { code: "no", flag: "🇳🇴", name: "Norwegian", rows: ["1234567890", "qwertyuiopå", "asdfghjkløæ", "zxcvbnm"] },
    { code: "dk", flag: "🇩🇰", name: "Danish", rows: ["1234567890", "qwertyuiopå", "asdfghjklæø", "zxcvbnm"] },
    { code: "fi", flag: "🇫🇮", name: "Finnish", rows: ["1234567890", "qwertyuiopå", "asdfghjklöä", "zxcvbnm"] },
    { code: "de", flag: "🇩🇪", name: "German", rows: ["1234567890ß", "qwertzuiopü", "asdfghjklöä", "yxcvbnm"] },
    { code: "fr", flag: "🇫🇷", name: "French", rows: ["1234567890çà", "azertyuiop", "qsdfghjklm", "wxcvbnéè"] },
    { code: "es", flag: "🇪🇸", name: "Spanish", rows: ["1234567890", "qwertyuiop", "asdfghjklñ", "zxcvbnm"] }
]

function find(code) {
    return all.find(entry => entry.code === code) ?? all[0]
}
