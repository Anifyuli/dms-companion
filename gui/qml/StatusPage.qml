import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    property var style
    property var tr

    readonly property var status: companion.status

    function stateValue(key, suffix) {
        return String(page.status[key + "." + suffix] || "")
    }

    function unitValue(key, suffix) {
        return String(page.status["unit." + key + "." + suffix] || "")
    }

    function isRunning(key) {
        return page.stateValue(key, "active") === "active"
    }

    function unitRunning(key) {
        return page.unitValue(key, "active") === "active"
    }

    function stateText(key) {
        return page.isRunning(key) ? page.tr.t("active") : page.tr.t("inactive")
    }

    function enabledText(key) {
        return page.stateValue(key, "enabled") === "enabled"
               ? page.tr.t("enabled") : page.tr.t("disabled")
    }

    function moduleUnit(key) {
        return "dms-companion-" + key + ".service"
    }

    function countStatusRows() {
        var count = 0
        var stack = [page]
        while (stack.length > 0) {
            var o = stack.pop()
            if (o.objectName === "statusRow") {
                count += 1
            }
            var children = o.children || []
            for (var i = 0; i < children.length; ++i) {
                stack.push(children[i])
            }
        }
        return count
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        PageTitle {
            style: page.style
            tr: page.tr
            titleKey: "status"
            hint: page.tr.t("hintStatus")
        }

        Label {
            Layout.fillWidth: true
            text: {
                var keys = -1
                try { keys = Object.keys(page.status).length } catch (e) {}
                return "DEBUG type=" + typeof page.status + " keys=" + keys
                       + " rows=" + page.countStatusRows()
            }
            font.pixelSize: 14
            color: "red"
        }

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("statusModules")
        }

        SettingsGroup {
            style: page.style

            StatusStateRow {
                style: page.style
                title: page.tr.t("modIcons")
                subtitle: page.moduleUnit("icons")
                glyphName: "status"
                running: page.isRunning("icons")
                stateLabel: page.stateText("icons")
                enabledLabel: page.enabledText("icons")
            }

            StatusStateRow {
                style: page.style
                title: page.tr.t("modLoIcons")
                subtitle: page.moduleUnit("libreoffice-icons")
                glyphName: "status"
                running: page.isRunning("libreoffice-icons")
                stateLabel: page.stateText("libreoffice-icons")
                enabledLabel: page.enabledText("libreoffice-icons")
            }

            StatusStateRow {
                style: page.style
                title: page.tr.t("modKitty")
                subtitle: page.moduleUnit("kitty")
                glyphName: "status"
                running: page.isRunning("kitty")
                stateLabel: page.stateText("kitty")
                enabledLabel: page.enabledText("kitty")
            }

            StatusStateRow {
                style: page.style
                title: page.tr.t("modKvantum")
                subtitle: page.moduleUnit("kvantum")
                glyphName: "status"
                running: page.isRunning("kvantum")
                stateLabel: page.stateText("kvantum")
                enabledLabel: page.enabledText("kvantum")
            }

            StatusStateRow {
                style: page.style
                title: page.tr.t("modBtService")
                subtitle: page.moduleUnit("bluetooth")
                glyphName: "status"
                running: page.isRunning("bluetooth")
                stateLabel: page.stateText("bluetooth")
                enabledLabel: page.enabledText("bluetooth")
                last: true
            }
        }

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("statusRelated")
        }

        SettingsGroup {
            style: page.style

            StatusStateRow {
                style: page.style
                title: "dms.service"
                glyphName: "status"
                running: page.unitRunning("dms")
                stateLabel: page.unitRunning("dms")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitValue("dms", "enabled")
            }

            StatusStateRow {
                style: page.style
                title: "dms-splash.service"
                glyphName: "status"
                running: page.unitRunning("dms-splash")
                stateLabel: page.unitRunning("dms-splash")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitValue("dms-splash", "enabled")
            }

            StatusStateRow {
                style: page.style
                title: "niri.service"
                glyphName: "status"
                running: page.unitRunning("niri")
                stateLabel: page.unitRunning("niri")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitValue("niri", "enabled")
            }

            StatusStateRow {
                style: page.style
                title: "bluetooth.service"
                glyphName: "status"
                running: page.unitRunning("bluetooth")
                stateLabel: page.unitRunning("bluetooth")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitValue("bluetooth", "enabled")
            }

            StatusStateRow {
                style: page.style
                title: "dms-battery-threshold.service"
                glyphName: "status"
                running: page.unitRunning("dms-battery-threshold")
                stateLabel: page.unitRunning("dms-battery-threshold")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitValue("dms-battery-threshold", "enabled")
            }

            StatusStateRow {
                style: page.style
                title: "dms-companion-bluetooth-early.service"
                glyphName: "status"
                running: page.unitRunning("dms-companion-bluetooth-early")
                stateLabel: page.unitRunning("dms-companion-bluetooth-early")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitValue("dms-companion-bluetooth-early", "enabled")
                last: true
            }
        }

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("log")
        }

        SettingsGroup {
            style: page.style

            Item {
                Layout.fillWidth: true
                implicitHeight: 220

                Rectangle {
                    anchors.fill: parent
                    radius: page.style ? page.style.radiusS : 8
                    color: page.style ? page.style.controlNestedColor : "#1e1e24"
                }

                Flickable {
                    anchors.fill: parent
                    anchors.margins: 12
                    contentWidth: width
                    contentHeight: logText.implicitHeight
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    Text {
                        id: logText
                        width: parent.width
                        text: companion.log.length > 0 ? companion.log : "—"
                        font.family: page.style ? page.style.monoFontFamily : "monospace"
                        font.pixelSize: 11
                        color: page.style ? page.style.onSurfaceVariant : "#9a958f"
                        wrapMode: Text.Wrap
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("log")
                glyphName: "clear"
                last: true

                DuxButton {
                    style: page.style
                    text: page.tr.t("clear")
                    enabled: !companion.busy && companion.log.length > 0
                    onClicked: companion.clearLog()
                }
            }
        }
    }
}
