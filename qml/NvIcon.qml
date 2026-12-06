import QtQuick
import QtQuick.Shapes

// Stroke icon with a "pop" animation whenever the glyph changes and an optional spinner mode.
Item {
    id: root
    property string name: ""
    property color color: Theme.text
    property real size: 24
    property real strokeWidth: 2
    property bool spin: false
    property bool pop: true

    implicitWidth: size
    implicitHeight: size
    width: size
    height: size

    Behavior on color { ColorAnimation { duration: Theme.base } }

    Item {
        id: holder
        anchors.centerIn: parent
        width: 24
        height: 24
        scale: root.size / 24

        Shape {
            id: shape
            anchors.fill: parent
            antialiasing: true
            ShapePath {
                strokeColor: root.color
                strokeWidth: root.strokeWidth
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: Icons.paths[root.name] || "" }
            }
        }

        property real angle: 0
        rotation: root.spin ? angle : 0
        NumberAnimation on angle {
            running: root.spin
            from: 0
            to: 360
            duration: 900
            loops: Animation.Infinite
        }
    }

    onNameChanged: if (pop && root.visible && root.width > 0) popAnim.restart()

    SequentialAnimation {
        id: popAnim
        ParallelAnimation {
            NumberAnimation { target: shape; property: "opacity"; from: 0.0; to: 1.0; duration: Theme.base }
            NumberAnimation { target: shape; property: "scale"; from: 0.55; to: 1.0; duration: Theme.slow; easing.type: Easing.OutBack; easing.overshoot: 2.2 }
        }
    }
}
