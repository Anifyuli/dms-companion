import QtQuick 2.15

Item {
    id: label

    property var style
    property string text: ""
    property string hint: ""

    implicitWidth: column.implicitWidth
    implicitHeight: column.implicitHeight

    Column {
        id: column
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        spacing: label.style ? label.style.spacingXS : 2

        Text {
            text: label.text
            font.family: label.style ? label.style.fontFamily : "Noto Sans"
            font.pixelSize: 14
            font.weight: Font.Medium
            color: label.style ? label.style.primary : "#d0bcff"
        }

        Text {
            visible: label.hint.length > 0
            width: parent.width
            text: label.hint
            font.family: label.style ? label.style.fontFamily : "Noto Sans"
            font.pixelSize: 12
            color: label.style ? label.style.onSurfaceVariant : "#cac4cf"
            wrapMode: Text.Wrap
        }
    }
}
