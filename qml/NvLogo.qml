import QtQuick

Item {
    id: root
    property real size: 44
    property bool animated: true
    width: size
    height: size

    Rectangle {
        anchors.fill: parent
        radius: width * 0.3
        gradient: Gradient {
            orientation: Gradient.Vertical
            GradientStop { position: 0.0; color: Theme.primary }
            GradientStop { position: 1.0; color: Theme.accent }
        }
    }
    Rectangle {   // glossy highlight
        width: parent.width * 0.84
        height: parent.height * 0.4
        x: parent.width * 0.08
        y: parent.height * 0.05
        radius: height / 2
        color: "white"
        opacity: 0.16
    }
    NvIcon {
        id: arrow
        anchors.centerIn: parent
        size: root.size * 0.56
        name: "download"
        color: "white"
        strokeWidth: 2.4
        pop: false
        SequentialAnimation on anchors.verticalCenterOffset {
            running: root.animated
            loops: Animation.Infinite
            NumberAnimation { to: root.size * 0.035; duration: 900; easing.type: Easing.InOutSine }
            NumberAnimation { to: -root.size * 0.035; duration: 900; easing.type: Easing.InOutSine }
        }
    }
}
