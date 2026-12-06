import QtQuick

Item {
    id: root
    property string icon: ""
    property string tone: "neutral"   // neutral | primary | danger | success
    property real iconSize: 22
    property bool filled: false
    readonly property bool hovered: mouse.containsMouse
    signal clicked()

    activeFocusOnTab: true
    implicitWidth: Theme.hit
    implicitHeight: Theme.hit
    opacity: enabled ? 1.0 : 0.4

    readonly property color fg: tone === "primary" ? Theme.primary
                              : tone === "danger" ? Theme.danger
                              : tone === "success" ? Theme.success : Theme.textDim

    scale: mouse.pressed ? 0.88 : 1.0
    Behavior on scale { NumberAnimation { duration: Theme.fast; easing.type: Easing.OutBack } }

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: root.filled ? Theme.surfaceHi : "transparent"
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: root.fg
            opacity: mouse.pressed ? 0.20 : (root.hovered ? 0.11 : 0)
            Behavior on opacity { NumberAnimation { duration: Theme.fast } }
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -2
            radius: width / 2
            color: "transparent"
            border.width: 2
            border.color: Theme.primary
            opacity: root.activeFocus ? 0.8 : 0
        }
    }
    NvIcon {
        anchors.centerIn: parent
        name: root.icon
        size: root.iconSize
        color: root.hovered ? Theme.text : root.fg
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
    Keys.onReturnPressed: clicked()
    Keys.onSpacePressed: clicked()
}
