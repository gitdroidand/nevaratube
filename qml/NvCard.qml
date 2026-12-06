import QtQuick

// Elevated surface. Children go into `content`.
Item {
    id: root
    default property alias content: inner.data
    property real padding: Theme.pad
    property bool raised: true
    property color fill: Theme.surface
    property real radius: Theme.radius
    property bool outlined: true

    implicitWidth: inner.childrenRect.width + padding * 2
    implicitHeight: inner.childrenRect.height + padding * 2

    // cheap layered shadow (no GPU effects needed -> identical on every backend)
    Repeater {
        model: root.raised ? 3 : 0
        Rectangle {
            required property int index
            anchors.fill: parent
            anchors.topMargin: 2 + index * 2
            anchors.leftMargin: -index
            anchors.rightMargin: -index
            anchors.bottomMargin: -(3 + index * 2)
            radius: root.radius + index
            color: Theme.shadow
            opacity: 0.35 - index * 0.1
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: root.radius
        color: root.fill
        border.width: root.outlined ? 1 : 0
        border.color: Theme.outline
    }

    Item {
        id: inner
        x: root.padding
        y: root.padding
        width: root.width - root.padding * 2
        height: root.height - root.padding * 2
    }
}
