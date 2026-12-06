import QtQuick

// Sun <-> moon morph: rays rotate away while a "bite" circle slides in to form the crescent.
Item {
    id: root
    readonly property bool night: Theme.dark
    property color back: Theme.bg   // colour behind the glyph, used for the crescent "bite"
    signal clicked()
    implicitWidth: Theme.hit
    implicitHeight: Theme.hit
    activeFocusOnTab: true

    scale: mouse.pressed ? 0.88 : 1.0
    Behavior on scale { NumberAnimation { duration: Theme.fast; easing.type: Easing.OutBack } }

    Rectangle {
        id: plate
        anchors.fill: parent
        radius: width / 2
        color: mouse.containsMouse ? Theme.surfaceHi : "transparent"
        border.width: root.activeFocus ? 2 : 0
        border.color: Theme.primary
        Behavior on color { ColorAnimation { duration: Theme.fast } }
    }

    Item {
        id: glyph
        anchors.centerIn: parent
        width: 28
        height: 28
        rotation: root.night ? -40 : 0
        Behavior on rotation { NumberAnimation { duration: Theme.slow; easing.type: Easing.OutCubic } }

        Repeater {   // rays
            model: 8
            Rectangle {
                required property int index
                width: 2.4
                height: 4.5
                radius: 1.2
                x: glyph.width / 2 - width / 2
                y: root.night ? glyph.height / 2 - 2 : 0
                color: "#FFB020"
                opacity: root.night ? 0 : 1
                transform: Rotation {
                    origin.x: 1.2
                    origin.y: 14
                    angle: index * 45
                }
                Behavior on y { NumberAnimation { duration: Theme.slow; easing.type: Easing.OutCubic } }
                Behavior on opacity { NumberAnimation { duration: Theme.base } }
            }
        }

        Rectangle {   // body
            id: body
            anchors.centerIn: parent
            width: root.night ? 19 : 13
            height: width
            radius: width / 2
            color: root.night ? "#C7D2FE" : "#FFB020"
            Behavior on width { NumberAnimation { duration: Theme.slow; easing.type: Easing.OutBack } }
            Behavior on color { ColorAnimation { duration: Theme.slow } }
            clip: false
        }
        Rectangle {   // bite
            width: 15
            height: 15
            radius: 7.5
            color: mouse.containsMouse ? Theme.surfaceHi : root.back
            x: root.night ? 15 : 28
            y: root.night ? 3 : 14
            opacity: root.night ? 1 : 0
            Behavior on x { NumberAnimation { duration: Theme.slow; easing.type: Easing.OutCubic } }
            Behavior on y { NumberAnimation { duration: Theme.slow; easing.type: Easing.OutCubic } }
            Behavior on opacity { NumberAnimation { duration: Theme.base } }
        }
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
