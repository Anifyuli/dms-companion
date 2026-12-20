import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    property var style
    property var tr
    property var shortcuts: companion.guiShortcuts
    property var shortcutKeys: ["open", "refresh", "apply", "bluetooth"]
    property var draft: ({})

    function comboFor(key) {
        return key in page.draft ? page.draft[key]
                                 : String(page.shortcuts[key] || "")
    }

    function resetDraft() {
        page.draft = ({})
    }

    Connections {
        target: companion
        function onPrefsChanged() { page.resetDraft() }
    }

    function glyphFor(key) {
        if (key === "open") return "overview"
        if (key === "refresh") return "refresh"
        if (key === "apply") return "actions"
        return "bluetooth"
    }

    function shortcutLabel(key) {
        if (key === "open") return page.tr.t("openGui")
        if (key === "refresh") return page.tr.t("refreshGui")
        if (key === "apply") return page.tr.t("applyGui")
        return page.tr.t("btGui")
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        PageTitle {
            style: page.style
            tr: page.tr
            titleKey: "shortcutsTitle"
            hint: page.tr.t("shortcutsDesc")
        }


        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            Repeater {
                model: page.shortcutKeys

                SettingRow {
                    style: page.style
                    title: page.shortcutLabel(modelData)
                    glyphName: page.glyphFor(modelData)
                    tone: modelData === "open" ? "#d66ba0"
                          : modelData === "refresh" ? "#43a866"
                          : modelData === "apply" ? "#d9a83c"
                          : "#5b8def"
                    last: index === page.shortcutKeys.length - 1
                    DuxKeyCapture {
                        style: page.style
                        tr: page.tr
                        combo: page.comboFor(modelData)
                        allowClear: true
                        onCaptured: {
                            page.draft[modelData] = sequence
                            page.draft = page.draft
                        }
                        onCleared: {
                            page.draft[modelData] = ""
                            page.draft = page.draft
                        }
                    }
                }
            }
        }

        ButtonBar {
            DuxButton {
                style: page.style
                accent: true
                glyphName: "check"
                text: page.tr.t("save")
                enabled: !companion.busy && Object.keys(page.draft).length > 0
                onClicked: {
                    let ok = true
                    for (const key in page.draft) {
                        const value = String(page.draft[key] || "")
                        const saved = String(page.shortcuts[key] || "")
                        if (value === saved) {
                            continue
                        }
                        if (value.length === 0) {
                            ok = companion.clearGuiShortcut(key) && ok
                        } else {
                            ok = companion.setGuiShortcut(key, value) && ok
                        }
                    }
                    companion.reportSave(page.tr.t("shortcutsTitle"), ok)
                }
            }

            DuxButton {
                style: page.style
                variant: "tonal"
                glyphName: "rule"
                text: page.tr.t("validation")
                enabled: !companion.busy
                onClicked: companion.validateShortcuts()
            }
        }
    }
}
