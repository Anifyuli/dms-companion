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
    property var command: []
    property var toggleCommand: []
    property string daemonUnit: ""
    property bool last: false

    Layout.fillWidth: true
    implicitHeight: 72

    function activeValue() {
        return companion.status[action.statusKey + ".active"]
    }

    function isActive() {
        var value = activeValue()
        return value === "active" || value === true
    }

    function statusText() {
        var value = activeValue()
        if (value === "active" || value === true) return action.tr.t("active")
        if (value === "inactive") return action.tr.t("inactive")
        return action.tr.t("unknown")
    }

    SettingRow {
        anchors.fill: parent
        style: action.style
        title: action.title
        subtitle: action.description
        glyphName: "actions"
        last: action.last

        RowLayout {
            spacing: 8

            Rectangle {
                Layout.preferredWidth: 8
                Layout.preferredHeight: 8
                radius: 4
                color: action.isActive()
                       ? (action.style ? action.style.primary : "#6750a4")
                       : (action.style ? action.style.alpha(action.style.onSurfaceVariant, 0.45) : "#aaaaaa")
            }

            Label {
                Layout.preferredWidth: 58
                text: action.statusText()
                font.pixelSize: 12
                color: action.style ? action.style.onSurfaceVariant : "#777777"
            }

            DuxButton {
                visible: action.command.length > 0
                style: action.style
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
