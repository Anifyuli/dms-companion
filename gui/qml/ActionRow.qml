import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: action

    property var style
    property var tr
    property string title: ""
    property string description: ""
    property string statusKey: ""
    property string valueKey: ""
    property string glyphName: "actions"
    property color tone: "transparent"
    property string group: ""
    property var command: []
    property var toggleCommand: []
    property string daemonUnit: ""
    property bool powerSwitch: false
    property bool showServiceStatus: false
    // Long-running commands (e.g. Papirus rebuild) run detached: they must not
    // freeze every other button, only this row shows as busy.
    property bool detached: false
    property bool last: false

    readonly property string ownCommandLabel:
        "dms-companion " + action.command.join(" ")
    readonly property bool actionRunning:
        action.detached && companion.busyCommand === action.ownCommandLabel

    Layout.fillWidth: true
    // Follow the row instead of a fixed 72px, otherwise wrapped descriptions
    // overlap the next row.
    implicitHeight: inner.implicitHeight

    function activeValue() {
        return action.valueKey.length > 0
               ? companion.status[action.valueKey]
               : companion.status[action.statusKey + ".active"]
    }

    function isActive() {
        var value = activeValue()
        return value === "active" || value === "true" || value === true
    }

    function serviceActive() {
        return companion.status[action.statusKey + ".active"] === "active"
    }

    function serviceText() {
        return serviceActive() ? action.tr.t("serviceActive")
                               : action.tr.t("serviceInactive")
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
        id: inner
        anchors.fill: parent
        style: action.style
        title: action.title
        subtitle: action.description
        glyphName: action.glyphName
        tone: action.tone
        group: action.group
        last: action.last

        // Status badges and buttons are two groups; the whole thing wraps
        // between the groups when the row is too narrow, so no label is ever
        // dropped or clipped. Right-to-left keeps it hugging the right edge,
        // hence the buttons come first.
        Flow {
            id: controls
            Layout.fillWidth: true
            Layout.preferredWidth: buttonGroup.implicitWidth + statusGroup.implicitWidth + spacing
            Layout.alignment: Qt.AlignVCenter
            layoutDirection: Qt.RightToLeft
            spacing: 8

            RowLayout {
                id: buttonGroup
                height: 40
                spacing: 8

                DuxSwitch {
                    visible: action.powerSwitch
                    style: action.style
                    checked: action.isActive()
                    enabled: !companion.busy
                    onToggled: function(desired) {
                        if (desired !== action.isActive())
                            companion.run(action.toggleCommand)
                    }
                }

                DuxButton {
                    visible: action.command.length > 0 && !action.powerSwitch
                    style: action.style
                    variant: "filled"
                    glyphName: "check"
                    text: action.tr.t("apply")
                    enabled: !companion.busy && !action.actionRunning
                    onClicked: action.detached
                               ? companion.runDetached(action.command)
                               : companion.run(action.command)
                }

                DuxButton {
                    visible: action.toggleCommand.length > 0 && !action.powerSwitch
                    style: action.style
                    glyphName: "bluetooth"
                    text: action.tr.t("btGui")
                    enabled: !companion.busy
                    onClicked: companion.run(action.toggleCommand)
                }

                DuxButton {
                    visible: action.daemonUnit.length > 0
                    style: action.style
                    quiet: true
                    glyphName: "power"
                    text: action.serviceActive() ? action.tr.t("stop") : action.tr.t("start")
                    enabled: !companion.busy
                    onClicked: companion.runSystemctl([
                        action.serviceActive() ? "disable" : "enable", "--now", action.daemonUnit
                    ])
                }
            }

            RowLayout {
                id: statusGroup
                height: 40
                spacing: 8

                Rectangle {
                    Layout.preferredWidth: Math.max(76, statusRow.implicitWidth + 24)
                    Layout.preferredHeight: 28
                    radius: 14
                    color: action.style ? action.style.selectedPill : "#36343a"

                    RowLayout {
                        id: statusRow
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
                            font.family: action.style ? action.style.fontFamily : ""
                            font.pixelSize: 11
                            color: action.isActive()
                                   ? (action.style ? action.style.selectedText : "#d0bcff")
                                   : (action.style ? action.style.onSurfaceVariant : "#cac4cf")
                        }
                    }
                }

                Rectangle {
                    visible: action.showServiceStatus
                    Layout.preferredWidth: serviceRow.implicitWidth + 20
                    Layout.preferredHeight: 28
                    radius: 14
                    color: action.style
                           ? action.style.alpha(action.style.primary,
                                                action.serviceActive() ? 0.16 : 0.08)
                           : "#2a2a33"

                    Row {
                        id: serviceRow
                        anchors.centerIn: parent
                        spacing: 6

                        Rectangle {
                            width: 7
                            height: 7
                            radius: 4
                            anchors.verticalCenter: parent.verticalCenter
                            color: action.serviceActive()
                                   ? (action.style ? action.style.primary : "#8ab4f8")
                                   : (action.style ? action.style.alpha(action.style.onSurfaceVariant, 0.5)
                                                   : "#666666")
                        }

                        Label {
                            anchors.verticalCenter: parent.verticalCenter
                            text: action.serviceText()
                            font.family: action.style ? action.style.fontFamily : ""
                            font.pixelSize: 11
                            color: action.serviceActive()
                                   ? (action.style ? action.style.selectedText : "#d0bcff")
                                   : (action.style ? action.style.onSurfaceVariant : "#cac4cf")
                        }
                    }
                }
            }
        }
    }
}
