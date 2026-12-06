import QtQuick

// Staggered entrance: fades and floats its content in. Set `order` for the stagger.
Item {
    id: r
    property int order: 0
    default property alias content: holder.data
    width: parent ? parent.width : 0
    height: holder.height
    opacity: 0

    Item {
        id: holder
        width: r.width
        height: childrenRect.height
        transform: Translate { id: tr; y: 20 }
    }

    Component.onCompleted: anim.start()
    SequentialAnimation {
        id: anim
        PauseAnimation { duration: 40 + r.order * 70 }
        ParallelAnimation {
            NumberAnimation { target: r; property: "opacity"; to: 1; duration: Theme.slow }
            NumberAnimation { target: tr; property: "y"; to: 0; duration: Theme.slow; easing.type: Easing.OutCubic }
        }
    }
}
