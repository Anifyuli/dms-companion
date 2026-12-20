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

    function shortVersion(key) {
        let value = String(companion.status["component." + key] || "")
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
        }
        return key
    }

    function bluezText() {
        const version = page.shortVersion("bluez");
        return version ? "BlueZ " + version : page.tr.t("notInstalled");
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
                tone: "#9a6dd0"
                onClicked: companion.openDmsSettingsWith("personalization")
                ValueLabel {
                    style: page.style
                    rawText: page.modeText()
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("bluetooth")
                subtitle: page.bluezText()
                glyphName: "bluetooth"
                tone: "#5b8def"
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
                tone: "#3fa8a0"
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
                tone: "#43a866"
                onClicked: page.pageRequested(3)
                ValueLabel {
                    style: page.style
                    rawText: page.panelText()
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("loTheme")
                subtitle: page.shortVersion("libreoffice").length > 0
                          ? "LibreOffice " + page.shortVersion("libreoffice")
                          : page.tr.t("notInstalled")
                glyphName: "libreoffice"
                tone: "#d9703f"
                last: true
                onClicked: page.pageRequested(6)
                ValueLabel {
                    style: page.style
                    rawText: page.loThemeText()
                }
            }
        }

        ButtonBar {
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
