import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: action

    property var style
    property var tr
    property string title: ""
    property string description: ""
    property string statusKey: ""
    property string valueKey: ""
    property string glyphName: "actions"
    property var command: []
    property var toggleCommand: []
    property string daemonUnit: ""
    property bool last: false

    Layout.fillWidth: true
    implicitHeight: 72

    function activeValue() {
        return action.valueKey.length > 0
               ? companion.status[action.valueKey]
               : companion.status[action.statusKey + ".active"]
    }

    function isActive() {
        var value = activeValue()
        return value === "active" || value === "true" || value === true
    }

    function statusText() {
        var value = activeValue()
        if (value === "active" || value === "true" || value === true) {
            return action.tr.t("active")
        }
        if (value === "inactive" || value === "false") {
            return action.tr.t("inactive")
        }
        return action.tr.t("unknown")
    }

    SettingRow {
        anchors.fill: parent
        style: action.style
        title: action.title
        subtitle: action.description
        glyphName: action.glyphName
        last: action.last

        RowLayout {
            spacing: 8

            Rectangle {
                Layout.preferredWidth: 76
                Layout.preferredHeight: 28
                Layout.alignment: Qt.AlignVCenter
                radius: 14
                color: action.style ? action.style.selectedPill : "#36343a"

                RowLayout {
                    anchors.centerIn: parent
                    spacing: 6

                    Rectangle {
                        Layout.preferredWidth: 6
                        Layout.preferredHeight: 6
                        radius: 3
                        color: action.isActive()
                               ? (action.style ? action.style.primary : "#6750a4")
                               : (action.style ? action.style.alpha(action.style.onSurfaceVariant, 0.55) : "#aaaaaa")
                    }

                    Label {
                        text: action.statusText()
                        font.family: action.style ? action.style.fontFamily : "Noto Sans"
                        font.pixelSize: 11
                        color: action.style ? action.style.onSurfaceVariant : "#cac4cf"
                    }
                }
            }

            DuxButton {
                visible: action.command.length > 0
                style: action.style
                variant: "filled"
                text: action.tr.t("apply")
                enabled: !companion.busy
                onClicked: companion.run(action.command)
            }

            DuxButton {
                visible: action.toggleCommand.length > 0
                style: action.style
                text: action.tr.t("btGui")
                enabled: !companion.busy
                onClicked: companion.run(action.toggleCommand)
            }

            DuxButton {
                visible: action.daemonUnit.length > 0
                style: action.style
                quiet: true
                text: action.isActive() ? action.tr.t("stop") : action.tr.t("start")
                enabled: !companion.busy
                onClicked: companion.runSystemctl([
                    action.isActive() ? "disable" : "enable", "--now", action.daemonUnit
                ])
            }
        }
    }
}
