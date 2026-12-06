import QtQuick

// Segmented control with a sliding pill. model: [{label, icon}]
Item {
    id: root
    property var model: []
    property int currentIndex: 0
    signal activated(int index)

    implicitHeight: Theme.hit + 8
    implicitWidth: model.length * 110

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: Theme.surfaceHi
        border.width: 1
        border.color: Theme.outline
    }

    readonly property real cell: (width - 8) / Math.max(1, model.length)

    Rectangle {
        id: pill
        y: 4
        height: parent.height - 8
        width: root.cell
        x: 4 + root.currentIndex * root.cell
        radius: height / 2
        color: Theme.surface
        border.width: 1
        border.color: Theme.outline
        Behavior on x { NumberAnimation { duration: Theme.base; easing.type: Easing.OutBack; easing.overshoot: 1.1 } }

        Rectangle {   // subtle brand underline glow
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 3
            width: parent.width * 0.32
            height: 3
            radius: 2
            color: Theme.primary
            opacity: 0.85
        }
    }

    Row {
        x: 4
        y: 4
        height: parent.height - 8
        Repeater {
            model: root.model
            delegate: Item {
                required property int index
                required property var modelData
                width: root.cell
                height: parent.height
                readonly property bool sel: root.currentIndex === index
                Row {
                    anchors.centerIn: parent
                    spacing: 8
                    NvIcon {
                        visible: !!modelData.icon
                        anchors.verticalCenter: parent.verticalCenter
                        name: modelData.icon || ""
                        size: 18
                        color: sel ? Theme.primary : Theme.textDim
                    }
                    NvText {
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData.label
                        wrapMode: Text.NoWrap
                        font.weight: sel ? Font.DemiBold : Font.Medium
                        color: sel ? Theme.text : Theme.textDim
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: { root.currentIndex = index; root.activated(index) }
                }
            }
        }
    }
}
