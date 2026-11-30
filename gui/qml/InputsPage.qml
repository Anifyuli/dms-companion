import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: page

    property var style
    property var tr
    property var binds: companion.niriBinds

    SettingsPane {
        anchors.fill: parent
        style: page.style

        PageTitle {
            style: page.style
            tr: page.tr
            titleKey: "bindsTitle"
            hint: page.tr.t("bindsDesc")
        }


        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("niriNext")
                glyphName: "chevron"
                DuxKeyCapture {
                    id: nextBind
                    style: page.style
                    tr: page.tr
                    combo: page.binds.next || ""
                    onCaptured: companion.setNiriBind("next", sequence)
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("niriPrev")
                glyphName: "back"
                DuxKeyCapture {
                    id: prevBind
                    style: page.style
                    tr: page.tr
                    combo: page.binds.prev || ""
                    onCaptured: companion.setNiriBind("prev", sequence)
                }
            }

            SettingRow {
                style: page.style
                title: ""
                last: true
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: page.tr.t("captureFootnote")
                    font.pixelSize: 11
                    color: page.style ? page.style.onSurfaceVariant : "#777777"
                    elide: Text.ElideRight
                    Layout.maximumWidth: 480
                }
            }
        }

        SettingsGroup {
            Layout.fillWidth: true
            Layout.topMargin: page.style ? page.style.spacingL : 12
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("niriCooldown")
                glyphName: "inputs"
                DuxNumberStepper {
                    id: cooldownStepper
                    style: page.style
                    value: Number(page.binds.cooldownMs || 150)
                    minimum: 0
                    maximum: 5000
                    step: 50
                    suffix: " ms"
                    enabled: !companion.busy
                    onRequested: companion.setNiriCooldown(nextValue)
                }
            }

            SettingRow {
                style: page.style
                title: ""
                last: true
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: page.tr.t("cooldownFootnote")
                    font.pixelSize: 11
                    color: page.style ? page.style.onSurfaceVariant : "#777777"
                    elide: Text.ElideRight
                    Layout.maximumWidth: 480
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: page.style ? page.style.spacingM : 12
            Item { Layout.fillWidth: true }
            DuxButton {
                style: page.style
                variant: "tonal"
                text: page.tr.t("validation")
                enabled: !companion.busy
                onClicked: companion.validateShortcuts()
            }
        }
    }
}
