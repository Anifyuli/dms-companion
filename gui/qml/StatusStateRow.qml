import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

SettingRow {
    id: row

    property bool running: false
    property string stateLabel: ""
    property string enabledLabel: ""

    RowLayout {
        anchors.verticalCenter: parent.verticalCenter
        spacing: 8

        Rectangle {
            radius: 14
            implicitWidth: pill.implicitWidth + 20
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
                    anchors.verticalCenter: parent.verticalCenter
                    text: row.stateLabel
                    font.family: row.style ? row.style.fontFamily : ""
                    font.pixelSize: 11
                    color: row.running
                           ? (row.style ? row.style.selectedText : "#d0bcff")
                           : (row.style ? row.style.onSurfaceVariant : "#cac4cf")
                }
            }
        }

        Label {
            anchors.verticalCenter: parent.verticalCenter
            text: row.enabledLabel
            font.family: row.style ? row.style.fontFamily : ""
            font.pixelSize: 11
            color: row.style ? row.style.onSurfaceVariant : "#cac4cf"
        }
    }
}
