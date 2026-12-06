import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: win
    visible: true
    width: 1120
    height: 720
    minimumWidth: Theme.touch ? 0 : 340
    minimumHeight: Theme.touch ? 0 : 520
    title: "NevaraTube"
    color: Theme.bg

    // ---- responsive modes ------------------------------------------------
    readonly property bool compact: width < 720       // bottom navigation, single column
    readonly property bool wide: width >= 1080        // download + queue side by side
    property int page: 0                              // 0 new, 1 queue, 2 settings
    readonly property int shown: (wide && page === 1) ? 0 : page
    readonly property real railW: compact ? 0 : 92
    readonly property real topBarH: compact ? 60 : 0
    readonly property real bottomBarH: compact ? 72 : 0
    readonly property real homeW: wide ? Math.min(520, (width - railW) * 0.42) : width - railW

    SystemPalette { id: sys }
    Binding { target: Theme; property: "systemDark"; value: sys.window.hslLightness < 0.5 }
    Binding { target: Theme; property: "mode"; value: app.themeMode }

    function cycleTheme() { app.themeMode = Theme.dark ? 1 : 2 }

    readonly property var destinations: wide
        ? [{ icon: "download", label: qsTr("Download"), page: 0 }, { icon: "settings", label: qsTr("Settings"), page: 2 }]
        : [{ icon: "download", label: qsTr("New"), page: 0 }, { icon: "queue", label: qsTr("Queue"), page: 1 }, { icon: "settings", label: qsTr("Settings"), page: 2 }]

    // ---- content ---------------------------------------------------------
    Item {
        id: stage
        x: win.railW
        y: win.topBarH
        width: win.width - win.railW
        height: win.height - win.topBarH - win.bottomBarH

        HomePanel {
            id: home
            width: win.homeW - 0
            height: parent.height
            opacity: win.shown === 0 ? 1 : 0
            visible: opacity > 0.01
            enabled: win.shown === 0
            transform: Translate { y: win.shown === 0 ? 0 : 14; Behavior on y { NumberAnimation { duration: Theme.base; easing.type: Easing.OutCubic } } }
            Behavior on opacity { NumberAnimation { duration: Theme.base } }
        }

        Rectangle {   // divider between the panes
            visible: win.wide && win.shown === 0
            x: win.homeW
            width: 1
            height: parent.height - 32
            y: 16
            color: Theme.outline
        }

        QueuePanel {
            id: queue
            x: win.wide ? win.homeW : 0
            width: win.wide ? parent.width - win.homeW : parent.width
            height: parent.height
            property bool on: win.wide ? win.shown === 0 : win.shown === 1
            opacity: on ? 1 : 0
            visible: opacity > 0.01
            enabled: on
            transform: Translate { y: queue.on ? 0 : 14; Behavior on y { NumberAnimation { duration: Theme.base; easing.type: Easing.OutCubic } } }
            Behavior on opacity { NumberAnimation { duration: Theme.base } }
        }

        SettingsPage {
            id: settings
            width: parent.width
            height: parent.height
            opacity: win.shown === 2 ? 1 : 0
            visible: opacity > 0.01
            enabled: win.shown === 2
            transform: Translate { y: win.shown === 2 ? 0 : 14; Behavior on y { NumberAnimation { duration: Theme.base; easing.type: Easing.OutCubic } } }
            Behavior on opacity { NumberAnimation { duration: Theme.base } }
        }
    }

    // ---- navigation rail (tablet / desktop) ---------------------------------
    Rectangle {
        visible: !win.compact
        width: win.railW
        height: win.height
        color: Theme.bgAlt
        Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: Theme.outline }

        NvLogo { id: railLogo; size: 46; anchors.horizontalCenter: parent.horizontalCenter; y: 22 }

        Column {
            anchors.top: railLogo.bottom
            anchors.topMargin: 28
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 8
            Repeater {
                model: win.destinations
                NavButton {
                    required property var modelData
                    icon: modelData.icon
                    label: modelData.label
                    width: win.railW - 12
                    selected: win.shown === modelData.page
                    badge: modelData.page === 1 || (win.wide && modelData.page === 0) ? app.activeCount : 0
                    onClicked: win.page = modelData.page
                }
            }
        }

        ThemeToggle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 20
            back: Theme.bgAlt
            onClicked: win.cycleTheme()
        }
    }

    // ---- top bar + bottom bar (phone) ---------------------------------------
    Item {
        visible: win.compact
        width: win.width
        height: win.topBarH
        Row {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10
            NvLogo { size: 36; anchors.verticalCenter: parent.verticalCenter }
            NvText { text: "NevaraTube"; font.pixelSize: Theme.fontLead + 2; font.weight: Font.Bold; anchors.verticalCenter: parent.verticalCenter; wrapMode: Text.NoWrap }
        }
        ThemeToggle {
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            width: Theme.hit + 4
            height: Theme.hit + 4
            onClicked: win.cycleTheme()
        }
    }

    Rectangle {
        id: bottomBar
        visible: win.compact
        y: win.height - height
        width: win.width
        height: win.bottomBarH
        color: Theme.surface
        Rectangle { width: parent.width; height: 1; color: Theme.outline }
        Row {
            anchors.fill: parent
            Repeater {
                model: win.destinations
                NavButton {
                    required property var modelData
                    width: bottomBar.width / win.destinations.length
                    height: bottomBar.height
                    icon: modelData.icon
                    label: modelData.label
                    selected: win.shown === modelData.page
                    badge: modelData.page === 1 ? app.activeCount : 0
                    onClicked: win.page = modelData.page
                }
            }
        }
    }

    // ---- toast + legal ------------------------------------------------------
    Toast {
        id: toast
        x: (win.width - width) / 2
        y: win.height - height - win.bottomBarH - 22
        z: 20
        onActionTriggered: win.page = 1
    }
    Connections {
        target: app
        function onToast(message, kind) {
            const withView = kind === "success" && win.compact && win.page === 0 && message.indexOf("queue") >= 0
            toast.show(message, kind, withView ? qsTr("View") : "")
        }
    }

    DisclaimerPopup { id: disclaimer }
    Connections {
        target: app
        function onDisclaimerAcceptedChanged() { if (app.disclaimerAccepted) disclaimer.close() }
    }
    Component.onCompleted: if (!app.disclaimerAccepted) Qt.callLater(function () { disclaimer.open() })
}
