import QtQuick

// Value 0..1. `running` adds a moving sheen; `indeterminate` slides a block.
Item {
    id: root
    property real value: 0
    property bool running: false
    property bool indeterminate: false
    property color tint: Theme.primary
    property color tint2: Theme.accent
    implicitHeight: 8

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: Theme.surfaceHi
    }

    Item {
        id: clipBox
        anchors.fill: parent
        clip: true

        Rectangle {
            id: fill
            height: parent.height
            radius: height / 2
            width: root.indeterminate ? parent.width * 0.35
                                      : Math.max(root.value > 0 ? height : 0, parent.width * Math.min(1, Math.max(0, root.value)))
            Behavior on width { enabled: !root.indeterminate; NumberAnimation { duration: 420; easing.type: Easing.OutCubic } }
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: root.tint }
                GradientStop { position: 1.0; color: root.tint2 }
            }

            property real slideX: 0
            x: root.indeterminate ? slideX : 0
            NumberAnimation on slideX {
                running: root.indeterminate
                loops: Animation.Infinite
                from: -fill.width
                to: clipBox.width
                duration: 1200
                easing.type: Easing.InOutQuad
            }

            Item {   // sheen
                anchors.fill: parent
                clip: true
                visible: root.running && !root.indeterminate
                Rectangle {
                    id: sheen
                    width: 60
                    height: parent.height
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: "#00FFFFFF" }
                        GradientStop { position: 0.5; color: "#66FFFFFF" }
                        GradientStop { position: 1.0; color: "#00FFFFFF" }
                    }
                    SequentialAnimation on x {
                        running: root.running && !root.indeterminate
                        loops: Animation.Infinite
                        NumberAnimation { from: -60; to: Math.max(60, fill.width); duration: 1300; easing.type: Easing.InOutSine }
                        PauseAnimation { duration: 300 }
                    }
                }
            }
        }
    }
}
