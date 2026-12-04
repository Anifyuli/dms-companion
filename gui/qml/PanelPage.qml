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
    readonly property var positions: ["top", "bottom", "left", "right"]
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

    function currentPosition() {
        var pos = String(companion.status["dms.bar.position"] || "")
        return positions.indexOf(pos) >= 0 ? pos : "top"
    }

    function currentPositionIndex() {
        return positions.indexOf(page.currentPosition())
    }

    Connections {
        target: companion
        onCommandFinished: {
            if (label.startsWith("dms-companion panel")) {
                page.pendingIndex = -1
                page.refreshCombo()
            }
        }
        onPrefsChanged: {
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
                title: page.tr.t("panelPosition")
                DuxCombo {
                    id: panelPosition
                    Layout.preferredWidth: 220
                    style: page.style
                    model: [
                        page.tr.t("panelPositionTop"),
                        page.tr.t("panelPositionBottom"),
                        page.tr.t("panelPositionLeft"),
                        page.tr.t("panelPositionRight")
                    ]
                    currentIndex: page.currentPositionIndex()
                    enabled: !companion.busy
                    onActivated: function(index) {
                        companion.setPanelPosition(page.positions[index])
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("revealDelay")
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
