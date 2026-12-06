import QtQuick

Item {
    id: root
    readonly property int margin: width < 520 ? 16 : 24

    Item {
        id: header
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: root.margin
        anchors.rightMargin: root.margin
        anchors.topMargin: root.margin
        height: Theme.hit + 4

        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2
            NvText {
                text: qsTr("Downloads")
                font.pixelSize: Theme.fontTitle
                font.weight: Font.Bold
                wrapMode: Text.NoWrap
            }
            NvText {
                text: app.activeCount > 0 ? qsTr("%n active", "", app.activeCount) + " · " + qsTr("%n done", "", app.doneCount)
                                          : (list.count > 0 ? qsTr("%n done", "", app.doneCount) : qsTr("Nothing here yet"))
                color: Theme.textDim
                font.pixelSize: Theme.fontSmall + 1
                wrapMode: Text.NoWrap
            }
        }
        NvButton {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            kind: "tonal"
            icon: "trash"
            text: root.width > 420 ? qsTr("Clear finished") : ""
            enabled: app.finishedCount > 0
            opacity: enabled ? 1 : 0.0
            onClicked: app.clearFinished()
        }
    }

    ListView {
        id: list
        anchors.top: header.bottom
        anchors.topMargin: 12
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: root.margin
        anchors.rightMargin: root.margin
        clip: true
        spacing: 0
        model: app.downloads
        boundsBehavior: Flickable.StopAtBounds
        bottomMargin: 24

        delegate: DownloadItem {
            onCancelRequested: function (id) { app.cancel(id) }
            onRetryRequested: function (id) { app.retry(id) }
            onRemoveRequested: function (id) { app.remove(id) }
            onOpenRequested: app.openDownloadFolder()
        }

        add: Transition {
            ParallelAnimation {
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.base }
                NumberAnimation { property: "scale"; from: 0.94; to: 1; duration: Theme.slow; easing.type: Easing.OutBack }
                NumberAnimation { property: "y"; from: -24; duration: Theme.base; easing.type: Easing.OutCubic }
            }
        }
        displaced: Transition {
            NumberAnimation { properties: "y"; duration: Theme.base; easing.type: Easing.OutCubic }
        }
    }

    EmptyState {
        anchors.fill: list
        opacity: list.count === 0 ? 1 : 0
        visible: opacity > 0.01
        Behavior on opacity { NumberAnimation { duration: Theme.base } }
        icon: "download"
        title: qsTr("No downloads yet")
        subtitle: qsTr("Paste a link on the Download screen and your files will show up here.")
    }
}
