import QtQuick
import QtMultimedia

// A short film played over and over, without sound: what WhatsApp calls a GIF.
// Loaded only while one is shown, and Qt Multimedia with it.
VideoOutput {
    id: clip

    property url source
    readonly property bool failed: player.error !== MediaPlayer.NoError

    fillMode: VideoOutput.PreserveAspectFit

    MediaPlayer {
        id: player

        source: clip.source
        videoOutput: clip
        loops: MediaPlayer.Infinite
        onSourceChanged: play()
        Component.onCompleted: play()
    }
}
