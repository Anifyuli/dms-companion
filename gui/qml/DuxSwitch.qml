import QtQuick 2.15

Item {
    id: control

    property var style
    property bool checked: false
    signal toggled()

    implicitWidth: 52
    implicitHeight: 32
    activeFocusOnTab: true

    Accessible.role: Accessible.CheckBox
    Accessible.checked: control.checked
    Accessible.name: control.checked ? "On" : "Off"

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: control.checked
               ? (control.style ? control.style.primary : "#6750a4")
               : (control.style ? control.style.alpha(control.style.onSurface, 0.16) : "#cccccc")
    }

    Rectangle {
        x: control.checked ? width - height - 4 : 4
        y: 4
        width: 24
        height: 24
        radius: 12
        color: control.checked
               ? (control.style ? control.style.primaryText : "#ffffff")
               : (control.style ? control.style.alpha(control.style.onSurface, 0.72) : "#666666")

        Behavior on x {
            NumberAnimation { duration: 120 }
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -3
        radius: height / 2
        color: "transparent"
        border.width: control.activeFocus ? 1.5 : 0
        border.color: control.style ? control.style.focusColor : "#6750a4"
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
