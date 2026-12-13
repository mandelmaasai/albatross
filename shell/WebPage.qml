import QtQuick
import QtWebView

// A service on the web: a chat in Squid or a cloud drive in Diggy. Only used by
// the prototype on Mac.
WebView {
    property url start

    // A web page is a window of its own on top of Albatross's, and Qt does not
    // hide one that is created while it is not to be seen. So it is also moved
    // out of the way, or chats that run unseen would cover the home screen.
    x: visible ? 0 : width + 10000

    // WhatsApp turns away browsers it does not recognise, and on a Mac it
    // advertises its own app above the QR code. This is WebKit on Linux, which
    // Albatross is meant to be.
    httpUserAgent: "Mozilla/5.0 (X11; Linux x86_64) "
                   + "AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.0 Safari/605.1.15"
    onStartChanged: url = start
}
