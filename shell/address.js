.pragma library

// Turns what was typed in the address bar into a URL.
// Anything that does not look like an address becomes a DuckDuckGo search.
function toUrl(input) {
    const text = input.trim()
    if (text === "")
        return ""
    if (/^https?:\/\//i.test(text))
        return text
    // Devices on the home network, such as routers, often only speak http.
    if (/^(localhost|\d{1,3}(\.\d{1,3}){3})(:\d+)?(\/\S*)?$/i.test(text))
        return "http://" + text
    if (/^[^\s\/:@?#]+\.[^\s\/:@?#.\d]{2,}(:\d+)?([\/?#]\S*)?$/.test(text))
        return "https://" + text
    return "https://duckduckgo.com/?q=" + encodeURIComponent(text)
}
