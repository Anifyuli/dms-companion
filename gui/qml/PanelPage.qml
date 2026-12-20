import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    property var style
    property var tr
    property var panel: companion.panelPrefs
    property var selectors: ["index", "id", "name"]
    readonly property var modeValues: ["off", "fullscreen", "always"]
    property int pendingIndex: -1

    function modeIndex(prefs) {
        if (prefs.fullscreen_only) {
            return 1
        }
        return prefs.autohide ? 2 : 0
    }

    function currentModeIndex() {
        return modeIndex(page.panel)
    }

    function refreshCombo() {
        panelMode.currentIndex = page.pendingIndex >= 0
                                  ? page.pendingIndex
                                  : page.currentModeIndex()
    }

    function currentRevealIgnore() {
        return String(companion.status["dms.bar.revealIgnoreApps"] || "")
    }

    Connections {
        target: companion
        function onCommandFinished(label, success, output) {
            if (label.startsWith("dms-companion panel")) {
                page.pendingIndex = -1
                page.refreshCombo()
            }
        }
        function onPrefsChanged() {
            if (page.pendingIndex < 0) {
                page.refreshCombo()
            }
        }
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        PageTitle {
            style: page.style
            tr: page.tr
            titleKey: "panelTitle"
            hint: page.tr.t("panelDesc")
        }


        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("panelMode")
                glyphName: "panel"
                tone: "#3fa8a0"
                DuxCombo {
                    id: panelMode
                    Layout.preferredWidth: 220
                    style: page.style
                    model: [
                        page.tr.t("panelModeOff"),
                        page.tr.t("panelModeFullscreen"),
                        page.tr.t("panelModeAlways")
                    ]
                    currentIndex: page.pendingIndex >= 0
                                 ? page.pendingIndex
                                 : page.currentModeIndex()
                    enabled: !companion.busy
                    onActivated: function(index) {
                        page.pendingIndex = index
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("panelCornerReveal")
                subtitle: page.tr.t("panelCornerRevealHint")
                glyphName: "panel"
                tone: "#3fa8a0"
                DuxSwitch {
                    id: cornerSwitch
                    style: page.style
                    checked: String(companion.status["dms.bar.revealCornersOnly"] || "") === "true"
                    enabled: !companion.busy
                    onToggled: function(desired) {
                        companion.setPanelCornerReveal(desired)
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("panelCornerSize")
                subtitle: page.tr.t("panelCornerSizeHint")
                glyphName: "schedule"
                tone: "#d9a83c"
                DuxNumberStepper {
                    id: cornerSizeStepper
                    style: page.style
                    Layout.preferredWidth: 200
                    minimum: 24
                    maximum: 1200
                    step: 20
                    suffix: " px"
                    value: {
                        var raw = parseInt(companion.status["dms.bar.revealCornerSize"])
                        return isNaN(raw) ? 160 : raw
                    }
                    enabled: !companion.busy && cornerSwitch.checked
                    onRequested: function(next) {
                        companion.setPanelCornerSize(next)
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("panelRevealIgnore")
                subtitle: page.tr.t("panelRevealIgnoreHint")
                glyphName: "rule"
                tone: "#d9703f"
                DuxField {
                    id: revealIgnoreField
                    Layout.preferredWidth: 260
                    style: page.style
                    text: page.currentRevealIgnore()
                    enabled: !companion.busy
                    onAccepted: companion.setPanelRevealIgnore(text)
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("panelSuppress")
                subtitle: page.tr.t("panelSuppressHint")
                glyphName: "status"
                tone: "#8d9bb5"
                DuxSwitch {
                    id: suppressSwitch
                    style: page.style
                    checked: String(companion.status["dms.bar.revealSuppressed"] || "") === "true"
                    enabled: !companion.busy
                    onToggled: function(desired) {
                        companion.setPanelSuppress(desired)
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("revealDelay")
                glyphName: "schedule"
                tone: "#d9a83c"
                DuxField {
                    id: delayField
                    Layout.preferredWidth: 180
                    style: page.style
                    text: page.panel.reveal_delay
                    validator: IntValidator { bottom: 0; top: 5000 }
                    enabled: !companion.busy
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("barSelector")
                glyphName: "panel"
                tone: "#3fa8a0"
                DuxCombo {
                    id: panelSelector
                    Layout.preferredWidth: 180
                    style: page.style
                    model: page.selectors
                    currentIndex: Math.max(0, page.selectors.indexOf(page.panel.selector))
                    enabled: !companion.busy
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("barValue")
                glyphName: "text_fields"
                tone: "#5b8def"
                last: true
                DuxField {
                    id: panelValue
                    Layout.preferredWidth: 220
                    style: page.style
                    text: page.panel.value
                    enabled: !companion.busy
                }
            }
        }

        ButtonBar {
            DuxButton {
                style: page.style
                accent: true
                glyphName: "check"
                text: page.tr.t("save")
                enabled: !companion.busy
                onClicked: {
                    let ok = true
                    if (page.pendingIndex >= 0) {
                        ok = companion.setPanelMode(
                                 page.modeValues[page.pendingIndex]) && ok
                    }
                    ok = companion.setPanelDelay(Number(delayField.text)) && ok
                    ok = companion.setPanelTarget(panelSelector.currentText,
                                                  panelValue.text) && ok
                    companion.reportSave(page.tr.t("panelTitle"), ok)
                }
            }

            DuxButton {
                style: page.style
                variant: "tonal"
                glyphName: "refresh"
                text: page.tr.t("reloadPanel")
                enabled: !companion.busy
                onClicked: companion.run(["panel", "reload"])
            }

            DuxButton {
                style: page.style
                variant: "tonal"
                glyphName: "rule"
                text: page.tr.t("validation")
                enabled: !companion.busy
                onClicked: companion.run(["panel", "status"])
            }
        }
    }
}
