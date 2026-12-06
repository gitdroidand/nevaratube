import QtQuick

// kind: primary | tonal | ghost | danger
Item {
    id: root
    property string text: ""
    property string icon: ""
    property string kind: "primary"
    property bool busy: false
    property bool large: false
    readonly property bool hovered: mouse.containsMouse
    readonly property bool pressed: mouse.pressed
    signal clicked()

    activeFocusOnTab: true
    implicitHeight: large ? Theme.hitLarge : Theme.hit
    implicitWidth: Math.max(implicitHeight, row.implicitWidth + (root.text !== "" ? implicitHeight * 0.9 : 0))
    opacity: enabled ? 1.0 : 0.45
    Behavior on opacity { NumberAnimation { duration: Theme.fast } }

    scale: pressed ? 0.965 : (hovered && !Theme.touch ? 1.015 : 1.0)
    Behavior on scale { NumberAnimation { duration: Theme.fast; easing.type: Easing.OutQuad } }

    readonly property color fg: kind === "primary" ? Theme.primaryText
                              : kind === "danger" ? Theme.danger
                              : kind === "tonal" ? Theme.primary : Theme.text

    // glow under the primary button
    Rectangle {
        visible: root.kind === "primary" && root.enabled
        anchors.fill: bg
        anchors.topMargin: 6
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        anchors.bottomMargin: -6
        radius: height / 2
        color: Theme.primary
        opacity: root.hovered || root.pressed ? 0.38 : 0.24
        Behavior on opacity { NumberAnimation { duration: Theme.base } }
        z: -1
    }

    Rectangle {
        id: bg
        anchors.fill: parent
        radius: height / 2
        color: root.kind === "primary" ? "transparent"
             : root.kind === "tonal" ? Theme.primarySoft
             : root.kind === "danger" ? Theme.dangerSoft
             : (root.hovered ? Theme.surfaceHi : "transparent")
        Behavior on color { ColorAnimation { duration: Theme.fast } }

        Rectangle {   // brand gradient for the primary kind
            anchors.fill: parent
            radius: parent.radius
            visible: root.kind === "primary"
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: Theme.primary }
                GradientStop { position: 1.0; color: Theme.accent }
            }
        }

        Rectangle {   // hover / press highlight
            anchors.fill: parent
            radius: parent.radius
            color: "white"
            opacity: root.pressed ? 0.16 : (root.hovered && root.kind === "primary" ? 0.09 : 0)
            Behavior on opacity { NumberAnimation { duration: Theme.fast } }
        }

        Rectangle {   // keyboard focus ring
            anchors.fill: parent
            anchors.margins: -3
            radius: (height) / 2
            color: "transparent"
            border.width: 2
            border.color: Theme.primary
            opacity: root.activeFocus ? 0.8 : 0
            Behavior on opacity { NumberAnimation { duration: Theme.fast } }
        }
    }

    Row {
        id: row
        anchors.centerIn: parent
        spacing: 8
        NvIcon {
            visible: root.icon !== "" || root.busy
            anchors.verticalCenter: parent.verticalCenter
            name: root.busy ? "spinner" : root.icon
            spin: root.busy
            size: root.large ? 24 : 20
            color: root.fg
        }
        NvText {
            visible: root.text !== ""
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            color: root.fg
            font.pixelSize: root.large ? Theme.fontLead : Theme.fontBody
            font.weight: Font.DemiBold
            wrapMode: Text.NoWrap
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        enabled: root.enabled && !root.busy
        onClicked: root.clicked()
    }
    Keys.onReturnPressed: if (enabled && !busy) clicked()
    Keys.onSpacePressed: if (enabled && !busy) clicked()
}
