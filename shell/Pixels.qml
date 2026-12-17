pragma Singleton

import QtQuick

// How many times larger than it is drawn the home screen is shown. It is drawn
// on a surface of 1280×720 that is stretched to the window, so a picture that
// is made at the size it is drawn at would be blurred. Main keeps this up to
// date, in steps of a half, and the pictures on the home screen are made this
// much finer.
QtObject {
    property real stage: 1
}
