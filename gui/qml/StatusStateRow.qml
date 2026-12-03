import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

SettingRow {
    id: row
    objectName: "statusRow"
    Layout.fillWidth: true

    property bool running: false
    property string stateLabel: ""
    property string enabledLabel: ""

    RowLayout {
        Layout.alignment: Qt.AlignVCenter
        spacing: 8

        Rectangle {
            Layout.preferredWidth: 112
            Layout.maximumWidth: 160
            radius: 14
            implicitHeight: 28
            color: row.style
                   ? row.style.alpha(row.style.primary, row.running ? 0.16 : 0.08)
                   : "#2a2a33"

            Row {
                id: pill
                anchors.centerIn: parent
                spacing: 6

                Rectangle {
                    width: 7
                    height: 7
                    radius: 4
                    anchors.verticalCenter: parent.verticalCenter
                    color: row.running
                           ? (row.style ? row.style.primary : "#8ab4f8")
                           : (row.style ? row.style.alpha(row.style.onSurfaceVariant, 0.5)
                                        : "#666666")
                }
                Label {
                    width: Math.min(implicitWidth, 84)
                    anchors.verticalCenter: parent.verticalCenter
                    text: row.stateLabel
                    font.family: row.style ? row.style.fontFamily : ""
                    font.pixelSize: 11
                    color: row.running
                           ? (row.style ? row.style.selectedText : "#d0bcff")
                           : (row.style ? row.style.onSurfaceVariant : "#cac4cf")
                    elide: Text.ElideRight
                }
            }
        }

        Label {
            Layout.alignment: Qt.AlignVCenter
            Layout.preferredWidth: 80
            Layout.maximumWidth: 120
            text: row.enabledLabel
            font.family: row.style ? row.style.fontFamily : ""
            font.pixelSize: 11
            color: row.style ? row.style.onSurfaceVariant : "#cac4cf"
            elide: Text.ElideRight
        }
    }
}
