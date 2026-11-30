import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Button {
    id: control

    property var style
    property string glyphName: ""
    property bool accent: false
    property bool quiet: false

    implicitHeight: control.style ? control.style.buttonHeight : 40
    padding: 0

    background: Rectangle {
        readonly property real buttonRadius: control.implicitHeight / 2
        radius: buttonRadius
        color: !control.enabled
               ? (control.style ? control.style.alpha(control.style.onSurface, 0.04) : "#2b292f")
               : control.accent ? (control.style ? control.style.primary : "#d0bcff")
                                : control.quiet ? "transparent"
                                                : (control.style ? control.style.controlColor : "#2b292f")

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: control.style ? control.style.alpha(control.style.onSurface,
                                                       control.down ? 0.12 : control.hovered ? 0.08 : 0)
                                 : "transparent"
            visible: control.enabled
        }
    }

    contentItem: RowLayout {
        anchors.fill: parent
        anchors.leftMargin: control.text.length > 0 ? 16 : 8
        anchors.rightMargin: control.text.length > 0 ? 16 : 8
        spacing: control.glyphName.length > 0 && control.text.length > 0 ? 8 : 0

        DuxIcon {
            visible: control.glyphName.length > 0
            name: control.glyphName
            size: 20
            color: control.accent
                   ? (control.style ? control.style.primaryText : "#1b1b1b")
                   : (control.style ? control.style.onSurface : "#e6e0e9")
        }

        Label {
            visible: control.text.length > 0
            text: control.text
            font.family: control.style ? control.style.fontFamily : "Noto Sans"
            font.pixelSize: 14
            font.weight: Font.Medium
            color: control.accent
                   ? (control.style ? control.style.primaryText : "#1b1b1b")
                   : (control.style ? control.style.onSurface : "#e6e0e9")
            elide: Text.ElideRight
        }
    }
}
