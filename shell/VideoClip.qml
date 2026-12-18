import QtQuick
import QtMultimedia

// A short film played without sound: what WhatsApp calls a GIF, over and over, and
// the film that opens the login screen, once.
// Loaded only while one is shown, and Qt Multimedia with it.
VideoOutput {
    id: clip

    property url source
    // MediaPlayer.Infinite, or how many times it is played.
    property int loops: MediaPlayer.Infinite
    // Fills the whole space and cuts off what does not fit, instead of showing all of it.
    property bool cover: false
    // How far it has come, in milliseconds. Zero until the first picture is shown.
    readonly property int position: player.position
    readonly property bool failed: player.error !== MediaPlayer.NoError
    // Set when the first picture is there to be drawn.
    property bool pictured: false

    // Played as many times as asked for, and to its end.
    signal ended

    fillMode: cover ? VideoOutput.PreserveAspectCrop : VideoOutput.PreserveAspectFit

    Connections {
        target: clip.videoSink
        enabled: !clip.pictured

        function onVideoFrameChanged() {
            if (clip.videoSink.videoSize.width > 0)
                clip.pictured = true
        }
    }

    MediaPlayer {
        id: player

        source: clip.source
        videoOutput: clip
        loops: clip.loops
        onSourceChanged: play()
        onMediaStatusChanged: {
            if (mediaStatus === MediaPlayer.EndOfMedia)
                clip.ended()
        }
        Component.onCompleted: play()
    }
}
