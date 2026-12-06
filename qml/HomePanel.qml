import QtQuick

// "New download" screen: link -> preview -> format -> go.
Item {
    id: root
    signal downloadStarted()

    readonly property string normalized: app.normalizeUrl(urlField.text)
    readonly property bool valid: normalized !== ""
    property bool audio: false
    property string quality: "mp4"
    readonly property int margin: width < 520 ? 16 : 28

    function focusField() { urlField.forceFocus() }

    function submit() {
        if (!valid) { urlField.forceFocus(); return }
        if (app.download(normalized, quality)) {
            urlField.text = ""
            app.clearInfo()
            doneFlash.restart()
        }
    }

    Timer {   // debounce: fetch details shortly after the user stops typing / pastes
        id: debounce
        interval: 550
        onTriggered: root.valid ? app.fetchInfo(root.normalized) : app.clearInfo()
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: column.height + root.margin * 2
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.VerticalFlick

        Column {
            id: column
            x: Math.max(root.margin, (flick.width - width) / 2)
            y: root.margin
            width: Math.min(flick.width - root.margin * 2, 640)
            spacing: 18

            Reveal {
                order: 0
                Column {
                    width: parent.width
                    spacing: 6
                    NvText {
                        width: parent.width
                        text: qsTr("Download anything.")
                        font.pixelSize: Theme.fontHero
                        font.weight: Font.Bold
                        font.letterSpacing: -0.5
                    }
                    NvText {
                        width: parent.width
                        text: qsTr("Paste a link, pick a format, and it's yours.")
                        color: Theme.textDim
                        font.pixelSize: Theme.fontLead
                    }
                }
            }

            Reveal {
                order: 1
                NvField {
                    id: urlField
                    width: parent.width
                    placeholder: qsTr("Paste a video link")
                    valid: root.valid
                    onTextChanged: {
                        if (!root.valid) app.clearInfo()
                        debounce.restart()
                    }
                    onAccepted: root.submit()
                }
            }

            PreviewCard {
                width: parent.width
            }

            Reveal {
                order: 2
                Column {
                    width: parent.width
                    spacing: 12
                    NvText {
                        text: qsTr("Format")
                        color: Theme.textDim
                        font.weight: Font.DemiBold
                        font.pixelSize: Theme.fontSmall + 1
                        font.capitalization: Font.AllUppercase
                        font.letterSpacing: 1
                    }
                    NvSegmented {
                        width: parent.width
                        model: [{ label: qsTr("Video"), icon: "video" }, { label: qsTr("Audio"), icon: "music" }]
                        currentIndex: root.audio ? 1 : 0
                        onActivated: function (i) {
                            root.audio = i === 1
                            root.quality = root.audio ? "mp3" : "mp4"
                        }
                    }
                    Flow {
                        width: parent.width
                        spacing: 10
                        Repeater {
                            model: root.audio
                                   ? [{ t: "MP3", k: "mp3" }, { t: "M4A", k: "m4a" }]
                                   : [{ t: qsTr("Best"), k: "mp4" }, { t: "1080p", k: "mp4-1080" },
                                      { t: "720p", k: "mp4-720" }, { t: "480p", k: "mp4-480" }]
                            NvChip {
                                required property var modelData
                                text: modelData.t
                                selected: root.quality === modelData.k
                                onClicked: root.quality = modelData.k
                            }
                        }
                    }
                }
            }

            Reveal {
                order: 3
                Item {
                    width: parent.width
                    height: Theme.hitLarge + 10
                    NvButton {
                        id: goBtn
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        large: true
                        text: qsTr("Download")
                        icon: "download"
                        enabled: root.valid
                        onClicked: root.submit()
                    }
                    Rectangle {   // success flash after queuing
                        id: flash
                        anchors.fill: goBtn
                        radius: height / 2
                        color: Theme.success
                        opacity: 0
                        NvIcon { anchors.centerIn: parent; name: "check"; size: 26; color: "white"; strokeWidth: 3; pop: false }
                        SequentialAnimation {
                            id: doneFlash
                            NumberAnimation { target: flash; property: "opacity"; to: 1; duration: 160 }
                            PauseAnimation { duration: 520 }
                            NumberAnimation { target: flash; property: "opacity"; to: 0; duration: 320 }
                        }
                    }
                }
            }

            Reveal {
                order: 4
                visible: app.toolsChecked && (app.ytdlpVersion === "" || !app.ffmpegOk)
                height: visible ? holder2.height : 0
                Item {
                    id: holder2
                    width: parent.width
                    height: warn.height
                    NvCard {
                        id: warn
                        width: parent.width
                        height: warnCol.height + padding * 2
                        padding: 14
                        fill: Theme.warningSoft
                        raised: false
                        Row {
                            width: parent.width
                            spacing: 12
                            NvIcon { name: "alert"; size: 22; color: Theme.warning; y: 2 }
                            Column {
                                id: warnCol
                                width: parent.width - 34
                                spacing: 4
                                NvText {
                                    width: parent.width
                                    font.weight: Font.DemiBold
                                    text: app.ytdlpVersion === "" ? qsTr("yt-dlp was not found") : qsTr("ffmpeg was not found")
                                }
                                NvText {
                                    width: parent.width
                                    color: Theme.textDim
                                    font.pixelSize: Theme.fontSmall + 1
                                    text: Qt.platform.os === "windows"
                                          ? qsTr("Put yt-dlp.exe and ffmpeg.exe next to NevaraTube.exe, or add them to PATH, then restart.")
                                          : qsTr("Install yt-dlp and ffmpeg with your package manager, then restart.")
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
