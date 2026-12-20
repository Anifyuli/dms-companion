import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    property var style
    property var tr
    property string savedFamily: ""

    function syncSavedFamily() {
        page.savedFamily = String(companion.libreOfficeFamily || "")
    }

    Component.onCompleted: page.syncSavedFamily()

    Connections {
        target: companion
        function onPrefsChanged() { page.syncSavedFamily() }
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        PageTitle {
            style: page.style
            tr: page.tr
            titleKey: "loTitle"
            hint: page.tr.t("loDesc")
        }


        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("family")
                glyphName: "libreoffice"
                tone: "#d9703f"

                DuxCombo {
                    id: loFamily
                    Layout.preferredWidth: 260
                    style: page.style
                    editable: true
                    model: companion.libreOfficeStyles()
                    Component.onCompleted: {
                        const current = companion.libreOfficeFamily
                        const index = loFamily.find(current)
                        if (index >= 0) {
                            loFamily.currentIndex = index
                        } else {
                            loFamily.editText = current
                        }
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("syncSystemTheme")
                subtitle: page.tr.t("syncSystemThemeDesc")
                glyphName: "palette"
                tone: "#9a6dd0"
                last: true

                DuxSwitch {
                    style: page.style
                    checked: companion.status["libreoffice-icons.active"] === "active"
                    enabled: !companion.busy
                    onToggled: companion.runSystemctl([
                        desired ? "enable" : "disable", "--now",
                        "dms-companion-libreoffice-icons.service"
                    ])
                }
            }
        }

        ButtonBar {
            DuxButton {
                style: page.style
                accent: true
                glyphName: "check"
                text: page.tr.t("save")
                enabled: !companion.busy &&
                         loFamily.editText !== page.savedFamily
                onClicked: {
                    const ok = companion.setLibreOfficeFamily(loFamily.editText)
                    if (ok) {
                        page.savedFamily = loFamily.editText
                    }
                    companion.reportSave(page.tr.t("loTitle"), ok)
                }
            }

            DuxButton {
                style: page.style
                variant: "tonal"
                glyphName: "sync_alt"
                text: page.tr.t("apply")
                enabled: !companion.busy
                onClicked: companion.run(["libreoffice-icons", "apply"])
            }
        }
    }
}
