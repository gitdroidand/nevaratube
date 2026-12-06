import QtQuick

Item {
    id: root
    property string icon: "download"
    property string title: ""
    property string subtitle: ""

    Column {
        anchors.centerIn: parent
        spacing: 14
        width: Math.min(parent.width - 48, 320)

        Item {
            width: 112
            height: 112
            anchors.horizontalCenter: parent.horizontalCenter
            Rectangle {   // pulsing halo
                id: halo
                anchors.centerIn: parent
                width: 96
                height: 96
                radius: 48
                color: Theme.primarySoft
                SequentialAnimation on scale {
                    loops: Animation.Infinite
                    NumberAnimation { to: 1.14; duration: 1700; easing.type: Easing.InOutSine }
                    NumberAnimation { to: 1.0; duration: 1700; easing.type: Easing.InOutSine }
                }
            }
            Rectangle {
                anchors.centerIn: parent
                width: 72
                height: 72
                radius: 36
                color: Theme.surface
                border.width: 1
                border.color: Theme.outline
                NvIcon {
                    id: ic
                    anchors.centerIn: parent
                    name: root.icon
                    size: 32
                    color: Theme.primary
                    SequentialAnimation on anchors.verticalCenterOffset {
                        loops: Animation.Infinite
                        NumberAnimation { to: 4; duration: 1100; easing.type: Easing.InOutSine }
                        NumberAnimation { to: -4; duration: 1100; easing.type: Easing.InOutSine }
                    }
                }
            }
        }
        NvText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: root.title
            font.pixelSize: Theme.fontLead
            font.weight: Font.DemiBold
        }
        NvText {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: root.subtitle
            color: Theme.textDim
        }
    }
}
