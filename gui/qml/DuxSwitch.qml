import QtQuick 2.15

Item {
    id: control

    property var style
    property bool checked: false
    signal toggled()

    implicitWidth: control.style ? control.style.toggleWidth : 52
    implicitHeight: control.style ? control.style.toggleHeight : 32
    activeFocusOnTab: true

    Accessible.role: Accessible.CheckBox
    Accessible.checked: control.checked
    Accessible.name: control.checked ? "On" : "Off"

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: control.checked
               ? (control.style ? control.style.primary : "#d0bcff")
               : (control.style ? control.style.controlNestedColor : "#36343a")
    }

    Rectangle {
        readonly property real thumb: control.checked ? 28 : 24
        width: thumb
        height: thumb
        x: control.checked ? parent.width - thumb - 2 : 2
        y: (parent.height - thumb) / 2
        radius: thumb / 2
        color: control.checked
               ? (control.style ? control.style.primaryText : "#1b1b1b")
               : (control.style ? control.style.onSurfaceVariant : "#cac4cf")

        Behavior on x {
            NumberAnimation { duration: 120 }
        }
        Behavior on width {
            NumberAnimation { duration: 120 }
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -3
        radius: height / 2
        color: "transparent"
        border.width: control.activeFocus ? 2 : 0
        border.color: control.style ? control.style.focusColor : "#d0bcff"
    }

    MouseArea {
        anchors.fill: parent
        onClicked: control.toggle()
    }

    Keys.onSpacePressed: control.toggle()
    Keys.onReturnPressed: control.toggle()

    function toggle() {
        control.checked = !control.checked
        control.toggled()
    }
}
