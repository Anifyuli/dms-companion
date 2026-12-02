import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    property var style
    property var tr
    property var binds: companion.niriBinds
    property string nextDraft: ""
    property string prevDraft: ""
    property int cooldownDraft: -1
    property bool dirty: false

    function resetDrafts() {
        if (page.dirty) {
            return
        }
        page.nextDraft = String(page.binds.next || "")
        page.prevDraft = String(page.binds.prev || "")
        page.cooldownDraft = Number(page.binds.cooldownMs || 150)
    }

    Component.onCompleted: page.resetDrafts()

    Connections {
        target: companion
        onPrefsChanged: page.resetDrafts()
    }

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
                    combo: page.nextDraft
                    onCaptured: {
                        page.nextDraft = sequence
                        page.dirty = true
                    }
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
                    combo: page.prevDraft
                    onCaptured: {
                        page.prevDraft = sequence
                        page.dirty = true
                    }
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
                    value: page.cooldownDraft >= 0 ? page.cooldownDraft
                                                  : Number(page.binds.cooldownMs || 150)
                    minimum: 0
                    maximum: 5000
                    step: 50
                    suffix: " ms"
                    enabled: !companion.busy
                    onRequested: function(nextValue) {
                        page.cooldownDraft = nextValue
                        page.dirty = true
                    }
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
                glyphName: "rule"
                text: page.tr.t("validation")
                enabled: !companion.busy
                onClicked: companion.validateShortcuts()
            }

            DuxButton {
                style: page.style
                accent: true
                glyphName: "check"
                text: page.tr.t("save")
                enabled: !companion.busy && page.dirty
                onClicked: {
                    let ok = true
                    if (page.nextDraft !== String(page.binds.next || "")) {
                        ok = companion.setNiriBind("next", page.nextDraft) && ok
                    }
                    if (page.prevDraft !== String(page.binds.prev || "")) {
                        ok = companion.setNiriBind("prev", page.prevDraft) && ok
                    }
                    if (page.cooldownDraft >= 0 &&
                        page.cooldownDraft !== Number(page.binds.cooldownMs || 150)) {
                        ok = companion.setNiriCooldown(page.cooldownDraft) && ok
                    }
                    companion.reportSave(page.tr.t("bindsTitle"), ok)
                }
            }
        }
    }
}
