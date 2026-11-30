import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: row

    property var style
    property string title: ""
    property string subtitle: ""
    property string glyphName: ""
    property bool last: false
    default property alias content: trailing.data

    Layout.fillWidth: true
    implicitHeight: row.subtitle.length > 0 ? 72 : 56

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: row.style ? row.style.rowPaddingH : 20
        anchors.rightMargin: row.style ? row.style.rowPaddingH : 20
        spacing: row.style ? row.style.spacingL : 16

        Rectangle {
            visible: row.glyphName.length > 0
            Layout.preferredWidth: 36
            Layout.preferredHeight: 36
            radius: 18
            color: row.style ? row.style.iconCircle : "#e8def8"

            DuxIcon {
                anchors.centerIn: parent
                name: row.glyphName
                size: 19
                color: row.style ? row.style.primary : "#6750a4"
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2

            Label {
                Layout.fillWidth: true
                text: row.title
                font.pixelSize: 14
                font.weight: Font.Medium
                color: row.style ? row.style.onSurface : "#333333"
                elide: Text.ElideRight
            }

            Label {
                visible: row.subtitle.length > 0
                Layout.fillWidth: true
                text: row.subtitle
                font.pixelSize: 12
                color: row.style ? row.style.onSurfaceVariant : "#777777"
                elide: Text.ElideRight
            }
        }

        RowLayout {
            id: trailing
            Layout.fillWidth: true
            spacing: row.style ? row.style.spacingM : 12

            Item {
                Layout.fillWidth: true
            }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: row.style ? row.style.rowPaddingH : 20
        anchors.rightMargin: row.style ? row.style.rowPaddingH : 20
        height: 1
        visible: !row.last
        color: row.style ? row.style.dividerColor : "#dddddd"
    }
}
