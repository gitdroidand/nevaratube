import QtQuick

// Pill notification that slides in. Call show(text, kind) with kind: info | success | error.
Item {
    id: root
    property bool atBottom: true
    property string actionText: ""
    signal actionTriggered()

    property bool shown: false
    property string message: ""
    property string kind: "info"

    width: pill.width
    height: pill.height
    opacity: shown ? 1 : 0
    visible: opacity > 0.01
    y: 0
    transform: Translate { y: root.shown ? 0 : (root.atBottom ? 28 : -28)
        Behavior on y { NumberAnimation { duration: Theme.base; easing.type: Easing.OutBack } } }
    Behavior on opacity { NumberAnimation { duration: Theme.base } }

    function show(text, k, action) {
        message = text
        kind = k || "info"
        actionText = action || ""
        shown = true
        hideTimer.restart()
    }

    Timer { id: hideTimer; interval: 3200; onTriggered: root.shown = false }

    Rectangle {
        id: pill
        width: Math.min(row.implicitWidth + 32, 520)
        height: Theme.hit + 8
        radius: height / 2
        color: Theme.dark ? "#262D44" : "#1B1F2E"
        border.width: 1
        border.color: Theme.dark ? "#363F5E" : "#2B3148"

        Rectangle {
            anchors.fill: parent
            anchors.margins: -1
            z: -1
            radius: height / 2
            color: Theme.shadow
            anchors.topMargin: 6
            anchors.bottomMargin: -6
        }

        Row {
            id: row
            anchors.centerIn: parent
            spacing: 10
            NvIcon {
                anchors.verticalCenter: parent.verticalCenter
                name: root.kind === "error" ? "alert" : (root.kind === "success" ? "check" : "info")
                size: 20
                color: root.kind === "error" ? "#FB7185" : (root.kind === "success" ? "#34D399" : "#8F9BFF")
            }
            NvText {
                anchors.verticalCenter: parent.verticalCenter
                text: root.message
                color: "#F3F5FC"
                wrapMode: Text.NoWrap
                elide: Text.ElideRight
                width: Math.min(implicitWidth, 360)
                font.weight: Font.Medium
            }
            NvText {
                visible: root.actionText !== ""
                anchors.verticalCenter: parent.verticalCenter
                text: root.actionText
                color: "#9CB0FF"
                font.weight: Font.Bold
                wrapMode: Text.NoWrap
                MouseArea {
                    anchors.fill: parent
                    anchors.margins: -10
                    cursorShape: Qt.PointingHandCursor
                    onClicked: { root.shown = false; root.actionTriggered() }
                }
            }
        }
        MouseArea { anchors.fill: parent; z: -2; onClicked: root.shown = false }
    }
}
