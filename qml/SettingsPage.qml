import QtQuick
import QtQuick.Dialogs

Item {
    id: root
    readonly property int margin: width < 520 ? 16 : 28

    Loader {   // desktop only: native folder picker
        active: app.canChooseFolder
        sourceComponent: FolderDialog {
            id: dlg
            title: qsTr("Choose download folder")
            onAccepted: app.setDownloadDirFromUrl(selectedFolder)
        }
        onLoaded: root.folderDialog = item
    }
    property var folderDialog: null

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: col.height + root.margin * 2
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: col
            x: Math.max(root.margin, (flick.width - width) / 2)
            y: root.margin
            width: Math.min(flick.width - root.margin * 2, 640)
            spacing: 16

            NvText {
                text: qsTr("Settings")
                font.pixelSize: Theme.fontTitle
                font.weight: Font.Bold
                wrapMode: Text.NoWrap
            }

            // ---------- appearance ----------
            NvCard {
                width: parent.width
                height: appCol.height + padding * 2
                Column {
                    id: appCol
                    width: parent.width
                    spacing: 12
                    SettingRow {
                        icon: Theme.dark ? "moon" : "sun"
                        iconTint: Theme.dark ? "#A5B4FC" : "#F59E0B"
                        title: qsTr("Appearance")
                        subtitle: qsTr("Follow the system, or pick day or night")
                    }
                    NvSegmented {
                        width: parent.width
                        model: [{ label: qsTr("Auto"), icon: "auto" }, { label: qsTr("Day"), icon: "sun" }, { label: qsTr("Night"), icon: "moon" }]
                        currentIndex: app.themeMode
                        onActivated: function (i) { app.themeMode = i }
                    }
                }
            }

            // ---------- downloads ----------
            NvCard {
                width: parent.width
                height: dlCol.height + padding * 2
                Column {
                    id: dlCol
                    width: parent.width
                    spacing: 4
                    SettingRow {
                        icon: "folder"
                        title: qsTr("Save to")
                        subtitle: app.downloadDir
                        slotWidth: app.canChooseFolder ? Theme.hit * 2 + 6 : 0
                        Row {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.right: parent.right
                            visible: app.canChooseFolder
                            NvIconButton { icon: "folder"; tone: "primary"; onClicked: if (root.folderDialog) root.folderDialog.open() }
                            NvIconButton { icon: "external"; iconSize: 20; onClicked: app.openDownloadFolder() }
                        }
                    }
                    Rectangle { width: parent.width; height: 1; color: Theme.outline }
                    SettingRow {
                        icon: "queue"
                        iconTint: Theme.accent
                        title: qsTr("Parallel downloads")
                        subtitle: qsTr("How many files download at once")
                        slotWidth: Theme.hit * 2 + 44
                        Row {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.right: parent.right
                            NvIconButton { icon: "minus"; filled: true; enabled: app.maxParallel > 1; onClicked: app.maxParallel = app.maxParallel - 1 }
                            NvText {
                                width: 44
                                height: Theme.hit
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                text: app.maxParallel
                                font.pixelSize: Theme.fontLead
                                font.weight: Font.Bold
                            }
                            NvIconButton { icon: "plus"; filled: true; enabled: app.maxParallel < 6; onClicked: app.maxParallel = app.maxParallel + 1 }
                        }
                    }
                }
            }

            // ---------- android storage ----------
            NvCard {
                visible: app.needsStoragePermission
                width: parent.width
                height: visible ? stCol.height + padding * 2 : 0
                Column {
                    id: stCol
                    width: parent.width
                    spacing: 10
                    SettingRow {
                        icon: "lock"
                        iconTint: app.storageGranted ? Theme.success : Theme.warning
                        title: qsTr("File access")
                        subtitle: app.storageGranted ? qsTr("Granted. Files are saved in Download/Nevara.")
                                                     : qsTr("Allow access to all files so downloads can be saved in Download/Nevara.")
                    }
                    NvButton {
                        visible: !app.storageGranted
                        width: parent.width
                        text: qsTr("Grant access")
                        icon: "shield"
                        onClicked: app.requestStoragePermission()
                    }
                }
            }

            // ---------- Android cookies ----------
            NvCard {
                visible: app.isMobile
                width: parent.width
                height: cookiesCol.height + padding * 2
                Column {
                    id: cookiesCol
                    width: parent.width
                    spacing: 10
                    SettingRow {
                        icon: "lock"
                        iconTint: Theme.success
                        title: qsTr("YouTube / site cookies")
                        subtitle: qsTr("Import a Netscape cookies.txt file for videos that require sign-in.")
                    }
                    NvButton {
                        width: parent.width
                        text: qsTr("Import or replace cookies.txt")
                        icon: "download"
                        onClicked: app.importCookies()
                    }
                    NvButton {
                        width: parent.width
                        text: qsTr("Remove saved cookies")
                        icon: "close"
                        onClicked: app.removeCookies()
                    }
                    NvText {
                        width: parent.width
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall
                        wrapMode: Text.Wrap
                        text: qsTr("The file is copied into private app storage and applied automatically to yt-dlp. Export cookies in Netscape format. Cookies contain sensitive session data; do not share the file.")
                    }
                }
            }

            // ---------- tools ----------
            NvCard {
                width: parent.width
                height: toolCol.height + padding * 2
                Column {
                    id: toolCol
                    width: parent.width
                    spacing: 4
                    SettingRow {
                        icon: "terminal"
                        iconTint: app.ytdlpVersion !== "" ? Theme.success : Theme.danger
                        title: "yt-dlp"
                        subtitle: !app.toolsChecked ? qsTr("Checking…") : (app.ytdlpVersion !== "" ? qsTr("Version %1").arg(app.ytdlpVersion) : qsTr("Not found"))
                    }
                    Rectangle { width: parent.width; height: 1; color: Theme.outline }
                    SettingRow {
                        icon: "video"
                        iconTint: app.ffmpegOk ? Theme.success : Theme.warning
                        title: "ffmpeg"
                        subtitle: !app.toolsChecked ? qsTr("Checking…") : (app.ffmpegOk ? qsTr("Ready") : qsTr("Not found. Needed for merging video and audio, and for MP3."))
                        slotWidth: Theme.hit
                        NvIconButton { anchors.verticalCenter: parent.verticalCenter; anchors.right: parent.right; icon: "retry"; onClicked: app.checkTools() }
                    }
                }
            }

            // ---------- about ----------
            NvCard {
                width: parent.width
                height: aboutCol.height + padding * 2
                Column {
                    id: aboutCol
                    width: parent.width
                    spacing: 14
                    Row {
                        spacing: 14
                        NvLogo { size: 52; anchors.verticalCenter: parent.verticalCenter }
                        Column {
                            anchors.verticalCenter: parent.verticalCenter
                            NvText { text: "NevaraTube"; font.pixelSize: Theme.fontLead; font.weight: Font.Bold; wrapMode: Text.NoWrap }
                            NvText { text: qsTr("Version %1 · MIT license").arg(app.version); color: Theme.textDim; font.pixelSize: Theme.fontSmall + 1; wrapMode: Text.NoWrap }
                        }
                    }
                    NvText {
                        width: parent.width
                        color: Theme.textDim
                        font.pixelSize: Theme.fontSmall + 1
                        text: qsTr("NevaraTube is only a tool. You are responsible for having the right to download what you download, and for following the terms of the sites you use.")
                    }
                }
            }
        }
    }
}
