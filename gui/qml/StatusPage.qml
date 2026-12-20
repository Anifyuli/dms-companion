import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    property var style
    property var tr

    readonly property var status: companion.status

    Component.onCompleted: companion.refreshDaemonLog()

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

    function unitEnabledText(key) {
        const value = page.unitValue(key, "enabled")
        if (value === "enabled") return page.tr.t("enabled")
        if (value === "disabled") return page.tr.t("disabled")
        return value
    }

    function moduleUnit(key) {
        return "dms-companion-" + key + ".service"
    }

    function shortVersion(key) {
        let value = String(page.status["component." + key] || "")
            .replace(/^[A-Za-z-]+:\s*/, "");
        const name = page.properName(key)
            .replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
        return value.replace(new RegExp("^" + name + "( Manager)?\\s*", "i"), "");
    }

    function properName(key) {
        switch (key) {
        case "quickshell": return "Quickshell"
        case "niri": return "Niri"
        case "libreoffice": return "LibreOffice"
        case "kitty": return "Kitty"
        case "kvantum": return "Kvantum"
        case "bluez": return "BlueZ"
        case "flatpak": return "Flatpak"
        case "papirus": return "Papirus"
        case "dms": return "DMS"
        }
        return key
    }

    function dmsVersionText() {
        let value = String(page.status["dms.version"] || "")
            .replace(/^dms\s*/i, "")
        const codename = String(page.status["dms.codename"] || "")
        return codename.length > 0 ? value + " · " + codename : value
    }

    function chipInstalled(key) {
        return key === "dms"
               ? String(page.status["dms.version"] || "").length > 0
               : page.shortVersion(key).length > 0
    }

    function chipText(key) {
        if (!page.chipInstalled(key)) {
            return page.tr.t("notInstalled")
        }
        return key === "dms" ? page.dmsVersionText() : page.shortVersion(key)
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

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("statusModules")
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            StatusStateRow {
                style: page.style
                title: page.tr.t("modIcons")
                subtitle: page.moduleUnit("icons")
                glyphName: "status"
                tone: "#5b8def"
                running: page.isRunning("icons")
                stateLabel: page.stateText("icons")
                enabledLabel: page.enabledText("icons")
            }

            StatusStateRow {
                style: page.style
                title: page.tr.t("modLoIcons")
                subtitle: page.moduleUnit("libreoffice-icons")
                glyphName: "status"
                tone: "#d9703f"
                running: page.isRunning("libreoffice-icons")
                stateLabel: page.stateText("libreoffice-icons")
                enabledLabel: page.enabledText("libreoffice-icons")
            }

            StatusStateRow {
                style: page.style
                title: page.tr.t("modKitty")
                subtitle: page.moduleUnit("kitty")
                glyphName: "status"
                tone: "#3fa8a0"
                running: page.isRunning("kitty")
                stateLabel: page.stateText("kitty")
                enabledLabel: page.enabledText("kitty")
            }

            StatusStateRow {
                style: page.style
                title: page.tr.t("modKvantum")
                subtitle: page.moduleUnit("kvantum")
                glyphName: "status"
                tone: "#d66ba0"
                running: page.isRunning("kvantum")
                stateLabel: page.stateText("kvantum")
                enabledLabel: page.enabledText("kvantum")
            }

            StatusStateRow {
                style: page.style
                title: page.tr.t("modBtService")
                subtitle: page.moduleUnit("bluetooth")
                glyphName: "status"
                tone: "#5b8def"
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
            Layout.fillWidth: true
            style: page.style

            StatusStateRow {
                style: page.style
                title: "dms.service"
                glyphName: "status"
                tone: "#43a866"
                running: page.unitRunning("dms")
                stateLabel: page.unitRunning("dms")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitEnabledText("dms")
            }

            StatusStateRow {
                style: page.style
                title: "dms-splash.service"
                glyphName: "status"
                tone: "#9a6dd0"
                running: page.unitRunning("dms-splash")
                stateLabel: page.unitRunning("dms-splash")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitEnabledText("dms-splash")
            }

            StatusStateRow {
                style: page.style
                title: "niri.service"
                glyphName: "status"
                tone: "#d9a83c"
                running: page.unitRunning("niri")
                stateLabel: page.unitRunning("niri")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitEnabledText("niri")
            }

            StatusStateRow {
                style: page.style
                title: "bluetooth.service"
                glyphName: "status"
                tone: "#5b8def"
                running: page.unitRunning("bluetooth")
                stateLabel: page.unitRunning("bluetooth")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitEnabledText("bluetooth")
            }

            StatusStateRow {
                style: page.style
                title: "dms-battery-threshold.service"
                glyphName: "status"
                tone: "#43a866"
                running: page.unitRunning("dms-battery-threshold")
                stateLabel: page.unitRunning("dms-battery-threshold")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitEnabledText("dms-battery-threshold")
            }

            StatusStateRow {
                style: page.style
                title: "dms-companion-bluetooth-early.service"
                glyphName: "status"
                tone: "#3fa8a0"
                running: page.unitRunning("dms-companion-bluetooth-early")
                stateLabel: page.unitRunning("dms-companion-bluetooth-early")
                             ? page.tr.t("active") : page.tr.t("inactive")
                enabledLabel: page.unitEnabledText("dms-companion-bluetooth-early")
                last: true
            }
        }

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("components")
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            Flow {
                id: chipFlow
                Layout.fillWidth: true
                Layout.margins: page.style ? page.style.rowPaddingH : 18
                spacing: page.style ? page.style.spacingM : 8

                // Pill satu per baris saat lebar group menyempit.
                readonly property bool narrow: width > 0 && width < 480

                Repeater {
                    model: ["dms", "quickshell", "niri", "libreoffice", "kitty",
                            "kvantum", "bluez", "flatpak", "papirus"]

                    Rectangle {
                        id: chip
                        required property string modelData
                        readonly property bool installed:
                            page.chipInstalled(modelData)

                        radius: height / 2
                        height: 28
                        width: chipFlow.narrow ? chipFlow.width
                                               : chipLabel.width + 20
                        color: page.style
                               ? page.style.alpha(page.style.onSurface,
                                                  installed ? 0.08 : 0.04)
                               : "transparent"
                        border.color: page.style ? page.style.dividerColor
                                                 : "transparent"

                        Text {
                            id: chipLabel
                            anchors.centerIn: parent
                            text: page.properName(modelData) + "  " +
                                  page.chipText(modelData)
                            font.family: page.style ? page.style.fontFamily : ""
                            font.pixelSize: 12
                            color: chip.installed
                                   ? (page.style ? page.style.onSurface
                                                 : "#e6e0e9")
                                   : (page.style ? page.style.onSurfaceVariant
                                                 : "#9a958f")
                            elide: Text.ElideRight
                            width: Math.min(implicitWidth, chipFlow.width - 20)
                        }
                    }
                }
            }
        }

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("log")
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            Item {
                Layout.fillWidth: true
                // Shorter log boxes in short windows so the page is not mostly log.
                implicitHeight: Math.max(120, Math.min(220, page.height * 0.35))

                Rectangle {
                    anchors.fill: parent
                    radius: page.style ? page.style.radiusS : 8
                    color: page.style ? page.style.recessSurface : "#1e1e24"
                    border.width: 1
                    border.color: page.style ? page.style.alpha(page.style.outline, 0.35) : "#49454f"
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
                title: ""
                last: true

                Row {
                    spacing: page.style ? page.style.spacingM : 8

                    DuxButton {
                        style: page.style
                        variant: "outlined"
                        glyphName: "content_copy"
                        text: page.tr.t("copy")
                        enabled: companion.log.length > 0
                        onClicked: companion.copyLog()
                    }

                    DuxButton {
                        style: page.style
                        glyphName: "delete"
                        text: page.tr.t("clear")
                        enabled: !companion.busy && companion.log.length > 0
                        onClicked: companion.clearLog()
                    }
                }
            }
        }

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("daemonLog")
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            Item {
                Layout.fillWidth: true
                // Shorter log boxes in short windows so the page is not mostly log.
                implicitHeight: Math.max(120, Math.min(220, page.height * 0.35))

                Rectangle {
                    anchors.fill: parent
                    radius: page.style ? page.style.radiusS : 8
                    color: page.style ? page.style.recessSurface : "#1e1e24"
                    border.width: 1
                    border.color: page.style ? page.style.alpha(page.style.outline, 0.35) : "#49454f"
                }

                Flickable {
                    anchors.fill: parent
                    anchors.margins: 12
                    contentWidth: width
                    contentHeight: daemonLogText.implicitHeight
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    Text {
                        id: daemonLogText
                        width: parent.width
                        text: companion.daemonLog.length > 0
                              ? companion.daemonLog : "—"
                        font.family: page.style ? page.style.monoFontFamily : "monospace"
                        font.pixelSize: 11
                        color: page.style ? page.style.onSurfaceVariant : "#9a958f"
                        wrapMode: Text.Wrap
                    }
                }
            }

            SettingRow {
                style: page.style
                title: ""
                last: true

                Row {
                    spacing: page.style ? page.style.spacingM : 8

                    DuxButton {
                        style: page.style
                        variant: "outlined"
                        glyphName: "sync_alt"
                        text: page.tr.t("refresh")
                        onClicked: companion.refreshDaemonLog()
                    }

                    DuxButton {
                        style: page.style
                        variant: "outlined"
                        glyphName: "content_copy"
                        text: page.tr.t("copy")
                        enabled: companion.daemonLog.length > 0
                        onClicked: companion.copyDaemonLog()
                    }
                }
            }
        }
    }
}
