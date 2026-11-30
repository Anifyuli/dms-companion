import QtQuick
import QtQuick.Layouts

Item {
    id: group

    property var style
    default property alias content: column.data

    implicitWidth: column.implicitWidth
    implicitHeight: column.implicitHeight

    Rectangle {
        anchors.fill: parent
        radius: group.style ? group.style.radiusL : 16
        color: group.style ? group.style.rowColor : "#211f24"
    }

    ColumnLayout {
        id: column
        anchors.fill: parent
        spacing: 0
        clip: true
    }
}
