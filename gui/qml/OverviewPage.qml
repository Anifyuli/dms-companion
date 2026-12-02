import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    property var style
    property var tr

    signal pageRequested(int index)

    function modeText() {
        const mode = companion.status.mode || "";
        if (mode === "dark") return page.tr.t("dark");
        if (mode === "light") return page.tr.t("light");
        return page.tr.t("unknown");
    }

    function powerText() {
        const value = companion.status["bluetooth.power"];
        if (value === "true") return page.tr.t("on");
        if (value === "false") return page.tr.t("off");
        return page.tr.t("unknown");
    }

    function dmsVersionText() {
        const value = String(companion.status["dms.version"] || "");
        return value ? value.replace(/^dms\s+/i, "DMS ") : page.tr.t("unknown");
    }

    function panelText() {
        const prefs = companion.panelPrefs;
        if (prefs.fullscreen_only) return page.tr.t("panelModeFullscreen");
        if (prefs.autohide) return page.tr.t("panelModeAlways");
        return page.tr.t("panelModeOff");
    }

    function syncText() {
        const value = companion.status["libreoffice-icons.active"];
        if (value === "active") return page.tr.t("active");
        if (value === "inactive") return page.tr.t("inactive");
        return page.tr.t("unknown");
    }

    function loThemeText() {
        const family = String(companion.libreOfficeFamily || "");
        return family ? syncText() + " · " + family : syncText();
    }

    function componentText(key) {
        const value = String(companion.status["component." + key] || "");
        return value || page.tr.t("notInstalled");
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        PageTitle {
            style: page.style
            tr: page.tr
            titleKey: "overview"
            hint: page.tr.t("statusHint")
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("systemTheme")
                glyphName: "palette"
                onClicked: companion.openDmsSettingsWith("personalization")
                ValueLabel {
                    style: page.style
                    rawText: page.modeText()
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("bluetooth")
                subtitle: page.tr.t("btDesc")
                glyphName: "bluetooth"
                onClicked: page.pageRequested(1)
                ValueLabel {
                    style: page.style
                    rawText: page.powerText()
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("dmsVersion")
                glyphName: "version"
                onClicked: companion.openDmsSettingsWith("about")
                ValueLabel {
                    style: page.style
                    rawText: page.dmsVersionText()
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("autohide")
                glyphName: "panel"
                onClicked: page.pageRequested(3)
                ValueLabel {
                    style: page.style
                    rawText: page.panelText()
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("loTheme")
                glyphName: "libreoffice"
                last: true
                onClicked: page.pageRequested(6)
                ValueLabel {
                    style: page.style
                    rawText: page.loThemeText()
                }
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

            Repeater {
                model: [
                    { key: "quickshell", glyph: "splash" },
                    { key: "niri", glyph: "binds" },
                    { key: "libreoffice", glyph: "libreoffice" },
                    { key: "kitty", glyph: "kitty" },
                    { key: "kvantum", glyph: "kvantum" },
                    { key: "bluez", glyph: "bluetooth" },
                    { key: "flatpak", glyph: "flatpak" }
                ]

                SettingRow {
                    required property var modelData
                    style: page.style
                    title: modelData.key === "libreoffice" ? "LibreOffice" : modelData.key
                    glyphName: modelData.glyph
                    last: index === 6
                    ValueLabel {
                        style: page.style
                        rawText: page.componentText(modelData.key)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: page.style ? page.style.spacingM : 12

            Item { Layout.fillWidth: true }

            DuxButton {
                style: page.style
                variant: "outlined"
                glyphName: "splash"
                text: page.tr.t("previewSplash")
                enabled: !companion.busy
                onClicked: companion.previewSplash({})
            }
        }
    }
}
