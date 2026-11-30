import QtQuick 2.15
import QtQuick.Layouts 1.15

Item {
    id: group

    property var style
    default property alias content: column.data

    implicitWidth: column.implicitWidth
    implicitHeight: column.implicitHeight

    Rectangle {
        anchors.fill: parent
        radius: group.style ? group.style.radiusL : 16
        color: group.style ? group.style.rowColor : "#ffffff"
        border.width: 1
        border.color: group.style ? group.style.borderColor : "transparent"
    }

    ColumnLayout {
        id: column
        anchors.fill: parent
        spacing: 0
    }
}
