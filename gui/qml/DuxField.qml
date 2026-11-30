import QtQuick 2.15
import QtQuick.Controls 2.15

TextField {
    id: field

    property var style
    property string glyphName: ""

    implicitHeight: 40
    leftPadding: field.glyphName.length > 0 ? 38 : 12
    rightPadding: 12
    topPadding: 8
    bottomPadding: 8
    font.pixelSize: 14
    color: style ? style.onSurface : "#333333"
    placeholderTextColor: style ? style.alpha(style.onSurfaceVariant, 0.78) : "#888888"
    selectedTextColor: style ? style.primaryText : "#ffffff"
    selectionColor: style ? style.alpha(style.primary, 0.30) : "#cccccc"

    background: Rectangle {
        radius: field.style ? field.style.radiusM : 12
        color: field.style ? field.style.controlColor : "#eeeeee"
        border.width: 1
        border.color: field.style ? field.style.borderColor : "transparent"
    }

    DuxIcon {
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        visible: field.glyphName.length > 0
        name: field.glyphName
        size: 16
        color: field.style ? field.style.alpha(field.style.onSurfaceVariant, 0.85) : "#888888"
    }
}
