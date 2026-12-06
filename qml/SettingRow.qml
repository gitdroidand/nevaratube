import QtQuick

Item {
    id: root
    property string icon: ""
    property string title: ""
    property string subtitle: ""
    property color iconTint: Theme.primary
    default property alias trailing: slot.data
    property real slotWidth: 0   // reserved width for the trailing control (0 = none)

    width: parent ? parent.width : 300
    height: Math.max(Theme.hitLarge + 8, texts.implicitHeight + 20)

    Rectangle {
        id: badge
        width: 40
        height: 40
        radius: 13
        color: Qt.rgba(root.iconTint.r, root.iconTint.g, root.iconTint.b, Theme.dark ? 0.2 : 0.12)
        anchors.verticalCenter: parent.verticalCenter
        NvIcon { anchors.centerIn: parent; name: root.icon; size: 20; color: root.iconTint }
    }
    Column {
        id: texts
        anchors.left: badge.right
        anchors.leftMargin: 14
        anchors.right: slot.left
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2
        NvText { width: parent.width; text: root.title; font.weight: Font.DemiBold }
        NvText {
            width: parent.width
            visible: root.subtitle !== ""
            text: root.subtitle
            color: Theme.textDim
            font.pixelSize: Theme.fontSmall + 1
            maximumLineCount: 2
            elide: Text.ElideMiddle
        }
    }
    Item {
        id: slot
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        width: root.slotWidth
        height: parent.height
    }
}
