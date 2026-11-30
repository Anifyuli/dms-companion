import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Button {
    id: control

    property var style
    property string glyphName: ""
    property bool accent: false
    property bool quiet: false

    implicitHeight: 34
    padding: 0

    background: Rectangle {
        readonly property bool interactive: control.enabled && !control.quiet
        radius: control.style ? control.style.radiusM : 12
        color: !control.enabled
               ? (control.style ? control.style.alpha(control.style.onSurface, 0.04) : "#e0e0e0")
               : control.accent ? (control.style ? control.style.primary : "#6750a4")
                                : control.quiet ? "transparent"
                                                : (control.style ? control.style.controlColor : "#eeeeee")
        border.width: interactive && !control.accent ? 1 : 0
        border.color: control.style ? control.style.borderColor : "transparent"

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: control.style ? control.style.alpha(control.style.onSurface,
                                                       control.down ? 0.14 : control.hovered ? 0.08 : 0)
                                 : "transparent"
            visible: control.enabled
        }
    }

    contentItem: RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        spacing: 6

        DuxIcon {
            visible: control.glyphName.length > 0
            name: control.glyphName
            size: 16
            color: control.accent
                   ? (control.style ? control.style.primaryText : "#ffffff")
                   : (control.style ? control.style.onSurface : "#333333")
        }

        Label {
            visible: control.text.length > 0
            text: control.text
            font.pixelSize: 13
            color: control.accent
                   ? (control.style ? control.style.primaryText : "#ffffff")
                   : (control.style ? control.style.onSurface : "#333333")
            elide: Text.ElideRight
        }
    }
}
