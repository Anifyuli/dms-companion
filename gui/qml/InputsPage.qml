import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    property var style
    property var tr
    // The page follows whichever compositor the session runs. Provider ids
    // stay internal — the UI never names a compositor.
    property string provider: companion.activeCompositor || ""
    property var binds: ({})
    readonly property bool hasCompositor: provider.length > 0
    readonly property bool writable: hasCompositor && binds.writable === true
    // Cooldown is a niri binds.kdl concept; other providers have no cooldown
    // field, so the row only appears for the default provider.
    readonly property bool showCooldown: provider === "niri"
    property string nextDraft: ""
    property string prevDraft: ""
    property int cooldownDraft: -1
    property bool dirty: false

    function reloadBinds() {
        page.binds = page.hasCompositor
                     ? companion.workspaceBinds(page.provider) : ({})
    }

    function resetDrafts() {
        if (page.dirty) {
            return
        }
        page.nextDraft = String(page.binds.next || "")
        page.prevDraft = String(page.binds.prev || "")
        page.cooldownDraft = Number(page.binds.cooldownMs || 150)
    }

    onProviderChanged: {
        page.dirty = false
        page.reloadBinds()
        page.resetDrafts()
    }

    Component.onCompleted: {
        page.reloadBinds()
        page.resetDrafts()
    }

    Connections {
        target: companion
        function onPrefsChanged() {
            page.reloadBinds()
            page.resetDrafts()
        }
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

        Label {
            visible: !page.hasCompositor
            Layout.fillWidth: true
            text: page.tr.t("bindsNoCompositor")
            font.family: page.style ? page.style.fontFamily : ""
            font.pixelSize: 13
            color: page.style ? page.style.onSurfaceVariant : "#777777"
            wrapMode: Text.Wrap
        }

        Label {
            visible: page.hasCompositor && String(page.binds.error || "").length > 0
            Layout.fillWidth: true
            text: String(page.binds.error || "")
            font.family: page.style ? page.style.fontFamily : ""
            font.pixelSize: 12
            color: "#b3261e"
            wrapMode: Text.Wrap
        }

        SettingsGroup {
            visible: page.hasCompositor
            Layout.fillWidth: true
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("wsNext")
                glyphName: "forward"
                tone: "#43a866"
                DuxKeyCapture {
                    id: nextBind
                    style: page.style
                    tr: page.tr
                    readOnly: !page.writable
                    combo: page.nextDraft
                    onCaptured: {
                        page.nextDraft = sequence
                        page.dirty = true
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("wsPrev")
                glyphName: "back"
                tone: "#5b8def"
                DuxKeyCapture {
                    id: prevBind
                    style: page.style
                    tr: page.tr
                    readOnly: !page.writable
                    combo: page.prevDraft
                    onCaptured: {
                        page.prevDraft = sequence
                        page.dirty = true
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.margins: page.style ? page.style.rowPaddingH : 18
                Layout.topMargin: 12
                visible: !page.writable
                text: page.tr.t("bindsReadOnly")
                font.family: page.style ? page.style.fontFamily : ""
                font.pixelSize: 12
                color: page.style ? page.style.onSurfaceVariant : "#777777"
                wrapMode: Text.Wrap
            }

            Label {
                Layout.fillWidth: true
                Layout.margins: page.style ? page.style.rowPaddingH : 18
                Layout.topMargin: page.writable ? 12 : 4
                text: page.tr.t("captureFootnote")
                font.family: page.style ? page.style.fontFamily : ""
                font.pixelSize: 12
                color: page.style ? page.style.onSurfaceVariant : "#777777"
                wrapMode: Text.Wrap
            }
        }

        SettingsGroup {
            visible: page.hasCompositor && page.showCooldown
            Layout.fillWidth: true
            Layout.topMargin: page.style ? page.style.spacingL : 12
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("bindCooldown")
                glyphName: "schedule"
                tone: "#d9a83c"
                DuxNumberStepper {
                    id: cooldownStepper
                    style: page.style
                    value: page.cooldownDraft >= 0 ? page.cooldownDraft
                                                  : Number(page.binds.cooldownMs || 150)
                    minimum: 0
                    maximum: 5000
                    step: 50
                    suffix: " ms"
                    enabled: !companion.busy && page.writable
                    onRequested: function(nextValue) {
                        page.cooldownDraft = nextValue
                        page.dirty = true
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.margins: page.style ? page.style.rowPaddingH : 18
                Layout.topMargin: 12
                text: page.tr.t("cooldownFootnote")
                font.family: page.style ? page.style.fontFamily : ""
                font.pixelSize: 12
                color: page.style ? page.style.onSurfaceVariant : "#777777"
                wrapMode: Text.Wrap
            }
        }

        Label {
            visible: page.hasCompositor
            Layout.fillWidth: true
            Layout.topMargin: page.style ? page.style.spacingL : 12
            horizontalAlignment: Text.AlignHCenter
            text: page.tr.t("bindsExperimental")
            font.family: page.style ? page.style.fontFamily : ""
            font.pixelSize: 11
            color: page.style ? page.style.onSurfaceVariant : "#777777"
            wrapMode: Text.Wrap
        }

        ButtonBar {
            visible: page.hasCompositor
            DuxButton {
                style: page.style
                accent: true
                glyphName: "check"
                text: page.tr.t("save")
                enabled: !companion.busy && page.dirty && page.writable
                onClicked: {
                    let ok = true
                    if (page.nextDraft !== String(page.binds.next || "")) {
                        ok = companion.setWorkspaceBind(page.provider, "next",
                                                        page.nextDraft) && ok
                    }
                    if (page.prevDraft !== String(page.binds.prev || "")) {
                        ok = companion.setWorkspaceBind(page.provider, "prev",
                                                        page.prevDraft) && ok
                    }
                    if (page.showCooldown && page.cooldownDraft >= 0 &&
                        page.cooldownDraft !== Number(page.binds.cooldownMs || 150)) {
                        ok = companion.setNiriCooldown(page.cooldownDraft) && ok
                    }
                    companion.reportSave(page.tr.t("bindsTitle"), ok)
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
