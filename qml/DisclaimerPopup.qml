import QtQuick
import QtQuick.Controls

Popup {
    id: root
    modal: true
    closePolicy: Popup.NoAutoClose
    padding: 0
    x: parent ? Math.round((parent.width - width) / 2) : 0
    y: parent ? Math.round((parent.height - height) / 2) : 0
    width: parent ? Math.min(parent.width - 32, 520) : 480
    height: card.height

    Overlay.modal: Rectangle { color: Theme.scrim }

    enter: Transition {
        ParallelAnimation {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.base }
            NumberAnimation { property: "scale"; from: 0.9; to: 1; duration: Theme.slow; easing.type: Easing.OutBack }
        }
    }
    exit: Transition {
        ParallelAnimation {
            NumberAnimation { property: "opacity"; to: 0; duration: Theme.fast }
            NumberAnimation { property: "scale"; to: 0.94; duration: Theme.fast }
        }
    }
    background: Item {}

    contentItem: Item {
    NvCard {
        id: card
        width: parent.width
        padding: Theme.pad + 4
        height: col.height + padding * 2

        Column {
            id: col
            width: parent.width
            spacing: 14

            Row {
                spacing: 12
                Rectangle {
                    width: 46; height: 46; radius: 15
                    color: Theme.primarySoft
                    NvIcon { anchors.centerIn: parent; name: "shield"; size: 24; color: Theme.primary }
                }
                NvText {
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Before you start")
                    font.pixelSize: Theme.fontTitle - 4
                    font.weight: Font.Bold
                    wrapMode: Text.NoWrap
                }
            }

            Flickable {
                width: parent.width
                height: Math.min(textCol.height, 260)
                contentHeight: textCol.height
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                Column {
                    id: textCol
                    width: parent.width
                    spacing: 12
                    NvText {
                        width: parent.width
                        horizontalAlignment: Text.AlignRight
                        color: Theme.textDim
                        text: "NevaraTube صرفاً یک ابزار است. مسئولیت هرگونه استفاده‌ی غیرقانونی، از جمله نقض حقوق مالکیت فکری، بر عهده‌ی کاربر است و NevaraTube هیچ مسئولیتی در قبال عواقب آن ندارد. پیش از دانلود، از داشتن مجوز لازم اطمینان حاصل کنید."
                    }
                    Rectangle { width: parent.width; height: 1; color: Theme.outline }
                    NvText {
                        width: parent.width
                        color: Theme.textDim
                        text: "NevaraTube is a tool only. The user is solely responsible for any illegal use, including infringement of intellectual property rights, and NevaraTube accepts no liability for any consequences. Before downloading, make sure you have the necessary permission."
                    }
                }
            }

            Row {
                spacing: 10
                width: parent.width
                NvButton {
                    width: (parent.width - 10) * 0.4
                    kind: "ghost"
                    text: qsTr("Exit")
                    onClicked: Qt.quit()
                }
                NvButton {
                    width: (parent.width - 10) * 0.6
                    text: qsTr("I understand")
                    icon: "check"
                    onClicked: app.acceptDisclaimer()
                }
            }
        }
    }
    }
}
