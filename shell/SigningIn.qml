pragma Singleton

import QtQuick

// Between Albatross and the browser, where one signs in to a mail service or a
// cloud drive. Main hears of it here from every view.
QtObject {
    // The company's page has been opened, and the browser is to be seen.
    signal pageOpened()
    // The button on the page after signing in was pressed: back to "mail" or
    // "cloud", and the account or service there, or with "front" to what Albatross
    // shows already.
    signal backAsked(string kind, string service)
}
