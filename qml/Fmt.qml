pragma Singleton
import QtQuick

QtObject {
    function label(key) {
        switch (key) {
        case "mp3": return "MP3"
        case "m4a": return "M4A"
        case "mp4-1080": return "MP4 1080p"
        case "mp4-720": return "MP4 720p"
        case "mp4-480": return "MP4 480p"
        default: return "MP4 Best"
        }
    }
    function isAudio(key) { return key === "mp3" || key === "m4a" }
}
