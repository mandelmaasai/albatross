.pragma library

// The spell check languages to choose among under Settings, Regional settings:
// Hunspell's name for the dictionary, what it is called, the flag of its country
// and the package in Debian's own archive that brings it. Swedish and English
// come with Albatross; the others are downloaded from Debian.
var all = [
    { code: "sv_SE", name: "Swedish", flag: "🇸🇪", package: "hunspell-sv" },
    { code: "en_US", name: "English (US)", flag: "🇺🇸", package: "hunspell-en-us" },
    { code: "en_GB", name: "English (UK)", flag: "🇬🇧", package: "hunspell-en-gb" },
    { code: "nb_NO", name: "Norwegian (Bokmål)", flag: "🇳🇴", package: "hunspell-no" },
    { code: "nn_NO", name: "Norwegian (Nynorsk)", flag: "🇳🇴", package: "hunspell-no" },
    { code: "da_DK", name: "Danish", flag: "🇩🇰", package: "hunspell-da" },
    { code: "is_IS", name: "Icelandic", flag: "🇮🇸", package: "hunspell-is" },
    { code: "de_DE", name: "German", flag: "🇩🇪", package: "hunspell-de-de" },
    { code: "de_AT", name: "German (Austria)", flag: "🇦🇹", package: "hunspell-de-at" },
    { code: "de_CH", name: "German (Switzerland)", flag: "🇨🇭", package: "hunspell-de-ch" },
    { code: "nl_NL", name: "Dutch", flag: "🇳🇱", package: "hunspell-nl" },
    { code: "fr_FR", name: "French", flag: "🇫🇷", package: "hunspell-fr" },
    { code: "es_ES", name: "Spanish", flag: "🇪🇸", package: "hunspell-es" },
    { code: "it_IT", name: "Italian", flag: "🇮🇹", package: "hunspell-it" },
    { code: "pt_PT", name: "Portuguese", flag: "🇵🇹", package: "hunspell-pt-pt" },
    { code: "pt_BR", name: "Portuguese (Brazil)", flag: "🇧🇷", package: "hunspell-pt-br" },
    { code: "pl_PL", name: "Polish", flag: "🇵🇱", package: "hunspell-pl" },
    { code: "cs_CZ", name: "Czech", flag: "🇨🇿", package: "hunspell-cs" },
    { code: "hu_HU", name: "Hungarian", flag: "🇭🇺", package: "hunspell-hu" },
    { code: "ru_RU", name: "Russian", flag: "🇷🇺", package: "hunspell-ru" },
    { code: "uk_UA", name: "Ukrainian", flag: "🇺🇦", package: "hunspell-uk" },
    { code: "el_GR", name: "Greek", flag: "🇬🇷", package: "hunspell-el" },
    { code: "tr_TR", name: "Turkish", flag: "🇹🇷", package: "hunspell-tr" },
    { code: "ar", name: "Arabic", flag: "🇸🇦", package: "hunspell-ar" }
]

function find(code) {
    return all.find(entry => entry.code === code)
           ?? { code: code, name: code, flag: "", package: "" }
}

// The languages in use, from how Prefs keeps them ("sv_SE,en_US").
function chosen(kept) {
    return kept.split(",").filter(code => code !== "")
}

function keep(codes) {
    return codes.join(",")
}

// The suggestion for a country, from the two letters of TimeZones.countryOf: the
// keyboard (keyboards.js) and the spell check language, either of them "" where
// Albatross has none. Finland has no Hunspell dictionary in Debian.
var regions = {
    SE: { keyboard: "se", spell: "sv_SE" },
    FI: { keyboard: "fi", spell: "" },
    AX: { keyboard: "fi", spell: "sv_SE" },
    NO: { keyboard: "no", spell: "nb_NO" },
    DK: { keyboard: "dk", spell: "da_DK" },
    IS: { keyboard: "", spell: "is_IS" },
    DE: { keyboard: "de", spell: "de_DE" },
    AT: { keyboard: "de", spell: "de_AT" },
    CH: { keyboard: "", spell: "de_CH" },
    NL: { keyboard: "", spell: "nl_NL" },
    FR: { keyboard: "fr", spell: "fr_FR" },
    ES: { keyboard: "es", spell: "es_ES" },
    IT: { keyboard: "", spell: "it_IT" },
    PT: { keyboard: "", spell: "pt_PT" },
    BR: { keyboard: "", spell: "pt_BR" },
    PL: { keyboard: "", spell: "pl_PL" },
    CZ: { keyboard: "", spell: "cs_CZ" },
    HU: { keyboard: "", spell: "hu_HU" },
    GR: { keyboard: "", spell: "el_GR" },
    TR: { keyboard: "", spell: "tr_TR" },
    UA: { keyboard: "", spell: "uk_UA" },
    US: { keyboard: "us", spell: "en_US" },
    GB: { keyboard: "", spell: "en_GB" },
    IE: { keyboard: "", spell: "en_GB" }
}

function suggestion(country) {
    return regions[country] ?? { keyboard: "", spell: "" }
}
