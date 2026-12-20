import QtQuick
import QtQuick.Controls

TextField {
    id: field

    property var style
    property string glyphName: ""
    property real trailingInset: 0
    // Drawn manually: the Material style floats the built-in placeholderText
    // above the frame on focus, which looked like clipped text over the
    // outline. This hint stays centered and hides on the first keystroke.
    property string placeholderHint: ""

    implicitHeight: field.style ? field.style.searchHeight : 48
    leftPadding: field.glyphName.length > 0 ? 44 : 16
    rightPadding: field.trailingInset > 0 ? field.trailingInset : 16
    topPadding: 8
    bottomPadding: 8
    font.family: field.style ? field.style.fontFamily : ""
    font.pixelSize: 14
    verticalAlignment: Text.AlignVCenter
    color: field.style ? field.style.onSurface : "#e6e0e9"
    placeholderTextColor: field.style ? field.style.alpha(field.style.onSurfaceVariant, 0.78) : "#888888"
    selectedTextColor: field.style ? field.style.primaryText : "#ffffff"
    selectionColor: field.style ? field.style.alpha(field.style.primary, 0.32) : "#777777"

    background: Rectangle {
        radius: field.style ? field.style.radiusM : 12
        color: field.style ? field.style.controlColor : "#2b292f"
        border.width: field.style ? (field.activeFocus ? 2 : 1) : 0
        border.color: field.activeFocus
                      ? (field.style ? field.style.focusColor : "transparent")
                      : (field.style
                         ? field.style.alpha(field.style.outline, 0.55)
                         : "#5a5560")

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

    Label {
        anchors.left: parent.left
        anchors.leftMargin: field.leftPadding
        anchors.right: parent.right
        anchors.rightMargin: field.rightPadding
        anchors.verticalCenter: parent.verticalCenter
        visible: field.placeholderHint.length > 0 && field.text.length === 0
        text: field.placeholderHint
        font.family: field.font.family
        font.pixelSize: field.font.pixelSize
        color: field.placeholderTextColor
        elide: Text.ElideRight
    }
}
