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
        spacing: 2

        Text {
            text: label.text
            font.pixelSize: 14
            font.weight: Font.Medium
            color: label.style ? label.style.primary : "#6750a4"
        }

        Text {
            visible: label.hint.length > 0
            width: parent.width
            text: label.hint
            font.pixelSize: 12
            color: label.style ? label.style.onSurfaceVariant : "#777777"
            wrapMode: Text.Wrap
        }
    }
}
