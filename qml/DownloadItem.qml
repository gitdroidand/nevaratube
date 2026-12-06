import QtQuick

// One row of the queue. Roles come from DownloadModel.
Item {
    id: root

    required property var itemId
    required property string title
    required property string url
    required property string format
    required property int taskState      // 0 queued 1 running 2 done 3 failed 4 cancelled
    required property double progress
    required property string speed
    required property string eta
    required property string error

    signal cancelRequested(var id)
    signal retryRequested(var id)
    signal removeRequested(var id)
    signal openRequested()

    readonly property bool queued: taskState === 0
    readonly property bool running: taskState === 1
    readonly property bool done: taskState === 2
    readonly property bool failed: taskState === 3
    readonly property bool cancelled: taskState === 4
    readonly property bool active: queued || running

    readonly property color stateColor: done ? Theme.success : failed ? Theme.danger
                                      : cancelled ? Theme.textFaint : Theme.primary

    readonly property string displayTitle: title !== "" ? title : url

    readonly property string subtitle: {
        if (queued) return qsTr("Waiting · %1").arg(Fmt.label(format))
        if (running) {
            var parts = [Math.round(progress) + "%"]
            if (speed !== "") parts.push(speed)
            if (eta !== "") parts.push(qsTr("%1 left").arg(eta))
            return parts.join("  ·  ")
        }
        if (done) return qsTr("Saved · %1").arg(Fmt.label(format))
        if (cancelled) return qsTr("Cancelled · %1").arg(Fmt.label(format))
        return error !== "" ? error : qsTr("Failed")
    }

    width: ListView.view ? ListView.view.width : 400
    height: card.height + 12

    NvCard {
        id: card
        width: parent.width
        height: body.height + padding * 2
        padding: Theme.touch ? 16 : 14
        raised: true

        Item {
            id: body
            width: parent.width
            readonly property real rowH: Math.max(ring.height, texts.implicitHeight)
            height: rowH + (root.active ? 16 : 0)

            ProgressRing {
                id: ring
                width: 52
                height: 52
                y: (body.rowH - height) / 2
                value: root.done ? 1 : root.progress / 100
                tint: root.stateColor
                spinning: root.running && root.progress <= 0.5
                NvIcon {
                    anchors.centerIn: parent
                    visible: !root.running
                    name: root.done ? "check" : root.failed ? "alert" : root.cancelled ? "x"
                          : Fmt.isAudio(root.format) ? "music" : "clock"
                    size: 22
                    color: root.stateColor
                    strokeWidth: root.done ? 2.8 : 2
                }
                NvText {
                    anchors.centerIn: parent
                    visible: root.running
                    text: Math.round(root.progress)
                    font.pixelSize: 14
                    font.weight: Font.Bold
                    color: Theme.text
                    wrapMode: Text.NoWrap
                }
            }

            Column {
                id: texts
                anchors.left: ring.right
                anchors.leftMargin: 14
                anchors.right: actions.left
                anchors.rightMargin: 6
                y: (body.rowH - implicitHeight) / 2
                spacing: 3
                NvText {
                    width: parent.width
                    text: root.displayTitle
                    font.weight: Font.DemiBold
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
                NvText {
                    width: parent.width
                    text: root.subtitle
                    color: root.failed ? Theme.danger : Theme.textDim
                    font.pixelSize: Theme.fontSmall + 1
                    maximumLineCount: root.failed ? 2 : 1
                    elide: Text.ElideRight
                }
            }

            Row {
                id: actions
                anchors.right: parent.right
                y: (body.rowH - height) / 2
                spacing: 0
                NvIconButton {
                    visible: root.active
                    icon: "x"
                    tone: "danger"
                    onClicked: root.cancelRequested(root.itemId)
                }
                NvIconButton {
                    visible: root.failed || root.cancelled
                    icon: "retry"
                    tone: "primary"
                    onClicked: root.retryRequested(root.itemId)
                }
                NvIconButton {
                    visible: root.done && !app.isMobile
                    icon: "folder"
                    onClicked: root.openRequested()
                }
                NvIconButton {
                    visible: !root.active
                    icon: "trash"
                    onClicked: root.removeRequested(root.itemId)
                }
            }

            NvProgressBar {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 6
                visible: root.active
                opacity: root.active ? 1 : 0
                value: root.progress / 100
                running: root.running
                indeterminate: root.queued || (root.running && root.progress <= 0.5)
                tint: root.queued ? Theme.textFaint : Theme.primary
                tint2: root.queued ? Theme.textFaint : Theme.accent
            }
        }
    }

    ListView.onRemove: removeAnim.start()

    SequentialAnimation {
        id: removeAnim
        PropertyAction { target: root; property: "ListView.delayRemove"; value: true }
        ParallelAnimation {
            NumberAnimation { target: card; property: "opacity"; to: 0; duration: 180 }
            NumberAnimation { target: card; property: "scale"; to: 0.92; duration: 180; easing.type: Easing.InQuad }
        }
        NumberAnimation { target: root; property: "height"; to: 0; duration: 160; easing.type: Easing.InOutQuad }
        PropertyAction { target: root; property: "ListView.delayRemove"; value: false }
    }
}
