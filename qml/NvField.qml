import QtQuick

// Rounded text input with leading icon and a trailing action (paste / clear).
Item {
    id: root
    property alias text: input.text
    property string placeholder: ""
    property string icon: "link"
    property bool valid: true
    property bool showPaste: true
    signal accepted()

    implicitHeight: Theme.hitLarge
    implicitWidth: 320

    function forceFocus() { input.forceActiveFocus() }

    Rectangle {
        id: box
        anchors.fill: parent
        radius: height / 2
        color: Theme.surface
        border.width: input.activeFocus ? 2 : 1
        border.color: !root.valid && input.text !== "" ? Theme.danger
                    : input.activeFocus ? Theme.primary : Theme.outline
        Behavior on border.color { ColorAnimation { duration: Theme.base } }

        // soft focus halo
        Rectangle {
            anchors.fill: parent
            anchors.margins: -5
            radius: height / 2
            color: "transparent"
            border.width: 5
            border.color: Theme.primary
            opacity: input.activeFocus ? 0.16 : 0
            Behavior on opacity { NumberAnimation { duration: Theme.base } }
        }
    }

    NvIcon {
        id: lead
        x: 18
        anchors.verticalCenter: parent.verticalCenter
        name: root.icon
        size: 22
        color: input.activeFocus ? Theme.primary : Theme.textFaint
    }

    TextInput {
        id: input
        anchors.left: lead.right
        anchors.leftMargin: 12
        anchors.right: trailing.left
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter
        color: Theme.text
        selectionColor: Theme.primary
        selectedTextColor: Theme.primaryText
        font.pixelSize: Theme.fontLead
        clip: true
        selectByMouse: true
        inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoPredictiveText
        onAccepted: root.accepted()

        Text {
            visible: input.text === "" && !input.preeditText
            anchors.verticalCenter: parent.verticalCenter
            text: root.placeholder
            color: Theme.textFaint
            font: input.font
            elide: Text.ElideRight
            width: parent.width
        }
    }

    Item {
        id: trailing
        width: Theme.hit
        height: Theme.hit
        anchors.right: parent.right
        anchors.rightMargin: 6
        anchors.verticalCenter: parent.verticalCenter

        NvIconButton {
            anchors.fill: parent
            icon: input.text === "" ? "paste" : "x"
            tone: input.text === "" ? "primary" : "neutral"
            visible: input.text !== "" || root.showPaste
            onClicked: {
                if (input.text === "") { input.forceActiveFocus(); input.paste() }
                else { input.text = ""; input.forceActiveFocus() }
            }
        }
    }
}
