import QtQuick

Item {
    id: root
    property string text: ""
    property bool selected: false
    signal clicked()

    implicitHeight: Theme.hit - 4
    implicitWidth: label.implicitWidth + 34 + (selected ? 22 : 0)
    Behavior on implicitWidth { NumberAnimation { duration: Theme.base; easing.type: Easing.OutCubic } }

    scale: mouse.pressed ? 0.94 : 1.0
    Behavior on scale { NumberAnimation { duration: Theme.fast; easing.type: Easing.OutBack } }

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: root.selected ? Theme.primarySoft : (mouse.containsMouse ? Theme.surfaceHi : Theme.surface)
        border.width: root.selected ? 2 : 1
        border.color: root.selected ? Theme.primary : Theme.outline
        Behavior on color { ColorAnimation { duration: Theme.fast } }
        Behavior on border.color { ColorAnimation { duration: Theme.base } }
    }
    Row {
        anchors.centerIn: parent
        spacing: 6
        NvIcon {
            visible: root.selected
            anchors.verticalCenter: parent.verticalCenter
            name: "check"
            size: 16
            color: Theme.primary
            strokeWidth: 2.6
        }
        NvText {
            id: label
            anchors.verticalCenter: parent.verticalCenter
            text: root.text
            wrapMode: Text.NoWrap
            font.weight: root.selected ? Font.DemiBold : Font.Medium
            color: root.selected ? Theme.primary : Theme.textDim
        }
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
