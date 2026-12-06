import QtQuick

// One destination. `vertical` = rail style (icon over label), otherwise bottom bar.
Item {
    id: root
    property string icon: ""
    property string label: ""
    property bool selected: false
    property int badge: 0
    signal clicked()

    implicitWidth: 72
    implicitHeight: 64
    activeFocusOnTab: true

    scale: mouse.pressed ? 0.92 : 1.0
    Behavior on scale { NumberAnimation { duration: Theme.fast; easing.type: Easing.OutBack } }

    Rectangle {   // icon plate that grows when selected
        id: plate
        anchors.horizontalCenter: parent.horizontalCenter
        y: 6
        height: 32
        width: root.selected ? 60 : 36
        radius: 16
        color: root.selected ? Theme.primarySoft : (mouse.containsMouse ? Theme.surfaceHi : "transparent")
        Behavior on width { NumberAnimation { duration: Theme.base; easing.type: Easing.OutBack; easing.overshoot: 1.2 } }
        Behavior on color { ColorAnimation { duration: Theme.base } }

        NvIcon {
            anchors.centerIn: parent
            name: root.icon
            size: 22
            color: root.selected ? Theme.primary : Theme.textDim
        }

        Rectangle {   // badge
            visible: root.badge > 0
            x: parent.width - 16
            y: -3
            width: Math.max(16, bt.implicitWidth + 8)
            height: 16
            radius: 8
            color: Theme.primary
            scale: root.badge > 0 ? 1 : 0
            Behavior on scale { NumberAnimation { duration: Theme.base; easing.type: Easing.OutBack } }
            NvText {
                id: bt
                anchors.centerIn: parent
                text: root.badge
                color: "white"
                font.pixelSize: 10
                font.weight: Font.Bold
                wrapMode: Text.NoWrap
            }
        }
    }
    NvText {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: plate.bottom
        anchors.topMargin: 4
        text: root.label
        font.pixelSize: 11
        font.weight: root.selected ? Font.DemiBold : Font.Medium
        color: root.selected ? Theme.text : Theme.textDim
        wrapMode: Text.NoWrap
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
