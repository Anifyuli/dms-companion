import QtQuick 2.15
import QtQuick.Controls 2.15

TextField {
    id: field

    property var style
    property string glyphName: ""
    property real trailingInset: 0

    implicitHeight: field.style ? field.style.searchHeight : 48
    leftPadding: field.glyphName.length > 0 ? 44 : 16
    rightPadding: field.trailingInset > 0 ? field.trailingInset : 16
    topPadding: 8
    bottomPadding: 8
    font.family: field.style ? field.style.fontFamily : "Noto Sans"
    font.pixelSize: 14
    color: field.style ? field.style.onSurface : "#e6e0e9"
    placeholderTextColor: field.style ? field.style.alpha(field.style.onSurfaceVariant, 0.78) : "#888888"
    selectedTextColor: field.style ? field.style.primaryText : "#ffffff"
    selectionColor: field.style ? field.style.alpha(field.style.primary, 0.32) : "#777777"

    background: Rectangle {
        radius: field.style ? field.style.radiusM : 12
        color: field.style ? field.style.controlColor : "#2b292f"
        border.width: field.activeFocus && field.style ? 2 : 0
        border.color: field.style ? field.style.focusColor : "transparent"

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: field.style ? field.style.alpha(field.style.onSurface,
                                                  field.hovered ? 0.08 : 0)
                               : "transparent"
        }
    }

    DuxIcon {
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.verticalCenter: parent.verticalCenter
        visible: field.glyphName.length > 0
        name: field.glyphName
        size: 20
        color: field.style ? field.style.alpha(field.style.onSurfaceVariant, 0.9) : "#888888"
    }
}
