import QtQuick

// Shows the result of app.fetchInfo(): skeleton -> info card -> or error.
Item {
    id: root
    readonly property int st: app.infoState
    readonly property real target: st === 0 ? 0 : (st === 3 ? 84 : 100)
    height: target
    Behavior on height { NumberAnimation { duration: Theme.base; easing.type: Easing.OutCubic } }
    opacity: target > 4 ? 1 : 0
    Behavior on opacity { NumberAnimation { duration: Theme.base } }
    visible: opacity > 0.01

    NvCard {
        id: card
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: Math.max(0, root.target - 6)
        padding: 12
        fill: Theme.surface

        // ---- thumbnail / skeleton ----
        Rectangle {
            id: thumb
            width: 112
            height: card.height - 24
            radius: 10
            color: Theme.surfaceHi
            visible: root.st !== 3
            border.width: 1
            border.color: Theme.outline

            Image {
                id: img
                anchors.fill: parent
                anchors.margins: 1
                source: root.st === 2 ? app.infoThumb : ""
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                opacity: status === Image.Ready ? 1 : 0
                Behavior on opacity { NumberAnimation { duration: Theme.slow } }
            }
            NvIcon {
                anchors.centerIn: parent
                name: "play"
                size: 26
                color: Theme.textFaint
                opacity: img.status === Image.Ready ? 0 : 0.7
                Behavior on opacity { NumberAnimation { duration: Theme.base } }
            }
            Rectangle {   // shimmer while loading
                visible: root.st === 1
                anchors.fill: parent
                radius: parent.radius
                color: "transparent"
                clip: true
                Rectangle {
                    width: 50
                    height: parent.height
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0; color: "#00FFFFFF" }
                        GradientStop { position: 0.5; color: Theme.dark ? "#22FFFFFF" : "#88FFFFFF" }
                        GradientStop { position: 1; color: "#00FFFFFF" }
                    }
                    SequentialAnimation on x {
                        running: root.st === 1
                        loops: Animation.Infinite
                        NumberAnimation { from: -50; to: 112; duration: 1100; easing.type: Easing.InOutSine }
                    }
                }
            }
        }

        // ---- error icon ----
        Rectangle {
            visible: root.st === 3
            width: 44
            height: 44
            radius: 22
            color: Theme.dangerSoft
            anchors.verticalCenter: parent.verticalCenter
            NvIcon { anchors.centerIn: parent; name: "alert"; size: 22; color: Theme.danger }
        }

        // ---- texts ----
        Item {
            x: root.st === 3 ? 58 : 124
            width: parent.width - x
            height: card.height - 24

            Column {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                spacing: 6
                visible: root.st === 2

                NvText {
                    width: parent.width
                    text: app.infoTitle
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    font.weight: Font.DemiBold
                    font.pixelSize: Theme.fontLead
                }
                Row {
                    spacing: 6
                    visible: app.infoDuration !== ""
                    NvIcon { anchors.verticalCenter: parent.verticalCenter; name: "clock"; size: 15; color: Theme.textFaint }
                    NvText { text: app.infoDuration; color: Theme.textDim; font.pixelSize: Theme.fontSmall; wrapMode: Text.NoWrap }
                }
            }
            Column {   // skeleton lines
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                spacing: 10
                visible: root.st === 1
                Rectangle { width: parent.width * 0.85; height: 14; radius: 7; color: Theme.surfaceHi }
                Rectangle { width: parent.width * 0.5; height: 12; radius: 6; color: Theme.surfaceHi }
                opacity: 0.6
                SequentialAnimation on opacity {
                    running: root.st === 1
                    loops: Animation.Infinite
                    NumberAnimation { to: 1.0; duration: 700; easing.type: Easing.InOutSine }
                    NumberAnimation { to: 0.5; duration: 700; easing.type: Easing.InOutSine }
                }
            }
            NvText {
                visible: root.st === 3
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                text: app.infoError
                color: Theme.danger
                maximumLineCount: 3
                elide: Text.ElideRight
                font.pixelSize: Theme.fontSmall + 1
            }
        }
    }

    // gentle shake when the lookup fails
    SequentialAnimation {
        id: shake
        NumberAnimation { target: card; property: "anchors.leftMargin"; to: 8; duration: 60 }
        NumberAnimation { target: card; property: "anchors.leftMargin"; to: -8; duration: 90 }
        NumberAnimation { target: card; property: "anchors.leftMargin"; to: 5; duration: 70 }
        NumberAnimation { target: card; property: "anchors.leftMargin"; to: 0; duration: 70 }
    }
    onStChanged: if (st === 3) shake.restart()
}
