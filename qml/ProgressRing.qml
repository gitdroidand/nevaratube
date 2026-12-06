import QtQuick
import QtQuick.Shapes

Item {
    id: root
    property real value: 0          // 0..1
    property color tint: Theme.primary
    property real thickness: 4
    property bool spinning: false
    default property alias content: center.data
    implicitWidth: 52
    implicitHeight: 52

    Shape {
        anchors.fill: parent
        antialiasing: true
        rotation: root.spinning ? spinAngle : 0
        property real spinAngle: 0
        NumberAnimation on spinAngle { running: root.spinning; from: 0; to: 360; duration: 1100; loops: Animation.Infinite }

        ShapePath {   // track
            strokeColor: Theme.surfaceHi
            strokeWidth: root.thickness
            fillColor: "transparent"
            PathAngleArc {
                centerX: root.width / 2; centerY: root.height / 2
                radiusX: root.width / 2 - root.thickness; radiusY: radiusX
                startAngle: 0; sweepAngle: 360
            }
        }
        ShapePath {   // value
            strokeColor: root.tint
            strokeWidth: root.thickness
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: root.width / 2; centerY: root.height / 2
                radiusX: root.width / 2 - root.thickness; radiusY: radiusX
                startAngle: -90
                sweepAngle: root.spinning ? 90 : 360 * Math.min(1, Math.max(0, root.value))
                Behavior on sweepAngle { NumberAnimation { duration: 420; easing.type: Easing.OutCubic } }
            }
        }
    }
    Item { id: center; anchors.fill: parent }
}
