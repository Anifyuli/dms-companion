import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: page

    property var style
    property var tr
    property var info: companion.splashInfo
    property var prefs: companion.splashPrefs
    property var draft: ({})
    readonly property bool companionSplashAvailable:
        companion.splashPrefs.splashAvailable === true
    readonly property bool isBrand: String(draft.layout || "") === "brand"
    readonly property bool isBottom: String(draft.layout || "") === "bottom"
    property bool detectedApplied: false

    function onLayoutChanged(index) {
        const layout = ["center", "minimal", "bottom", "brand"][index] || "center"
        page.draft.layout = layout
        if (layout === "brand") {
            // The brand layout always renders a spinner and a version strip.
            page.draft.indicator = "spinner"
            page.draft.showVersion = true
        }
    }

    Component.onCompleted: {
        page.resetDraft()
        if (page.info && page.info.available && !page.detectedApplied) {
            page.useDetectedSplash()
            page.detectedApplied = true
        }
    }

    function boolText(value) {
        return value ? page.tr.t("on") : page.tr.t("off")
    }

    function resetDraft() {
        const p = page.prefs || {};
        page.draft = {
            enabled: p.enabled === true || p.enabled === "true",
            theme: String(p.theme || "dark"),
            layout: String(p.layout || "center"),
            accent: String(p.accent || "#8ab4f8"),
            title: String(p.title || ""),
            message: String(p.message || ""),
            duration: Number(p.duration) || 1800,
            logo: String(p.logo || ""),
            font: String(p.font || ""),
            bgColor: String(p.bgColor || ""),
            textColor: String(p.textColor || ""),
            indicator: String(p.indicator || "bar"),
            indicatorColor: String(p.indicatorColor || ""),
            spinnerStyle: String(p.spinnerStyle || "arc"),
            logoSize: Number(p.logoSize) || 0,
            duxLogoSize: Number(p.duxLogoSize) || 0,
            showVersion: p.showVersion === true || p.showVersion === "true"
        };
    }

    function useDetectedSplash() {
        const info = page.info || {};
        const hex = function(v) {
            const m = /#[0-9a-fA-F]{6}/.exec(String(v || ""));
            return m ? m[0] : "";
        };
        page.draft.layout = "brand";
        page.draft.title = String(info.brand || page.draft.title || "");
        page.draft.bgColor = hex(info.background) || page.draft.bgColor;
        page.draft.textColor = hex(info.textColor) || page.draft.textColor;
        page.draft.font = String(info.fontFamily || page.draft.font || "");
        page.draft.logo = String(info.logo || page.draft.logo || "");
        page.draft.indicatorColor = hex(info.spinnerActive) || page.draft.indicatorColor;
        page.draft.showVersion = true;
    }

    function applyDraft() {
        const d = page.draft || {};
        let ok = true;
        const set = function(key, value) {
            ok = companion.setSplashPref(key, value) && ok;
        };
        set("enabled", d.enabled ? "true" : "false");
        set("theme", String(d.theme || "dark"));
        set("layout", String(d.layout || "center"));
        set("accent", String(d.accent || "#8ab4f8"));
        set("title", String(d.title || ""));
        set("message", String(d.message || ""));
        set("duration", String(d.duration || 1800));
        set("logo", String(d.logo || ""));
        set("font", String(d.font || ""));
        set("bgColor", String(d.bgColor || ""));
        set("textColor", String(d.textColor || ""));
        set("indicator", String(d.indicator || "bar"));
        set("indicatorColor", String(d.indicatorColor || ""));
        set("spinnerStyle", String(d.spinnerStyle || "arc"));
        set("logoSize", String(d.logoSize || 0));
        set("duxLogoSize", String(d.duxLogoSize || 0));
        set("showVersion", d.showVersion ? "true" : "false");
        companion.reportSave(page.tr.t("splashTitle"), ok);
    }

    Connections {
        target: companion
        function onPrefsChanged() {
            page.resetDraft()
        }
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        PageTitle {
            style: page.style
            tr: page.tr
            titleKey: "splashTitle"
            hint: page.tr.t("splashDesc")
        }


        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("splashPrefs")
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("splashEnabled")
                glyphName: "check"
                tone: "#43a866"

                DuxSwitch {
                    style: page.style
                    checked: page.draft.enabled === true
                    onToggled: function(desired) {
                        page.draft.enabled = desired
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("theme")
                glyphName: "palette"
                tone: "#9a6dd0"

                DuxCombo {
                    id: splashTheme
                    Layout.preferredWidth: 200
                    style: page.style
                    model: [page.tr.t("dark"), page.tr.t("light"), page.tr.t("accent")]
                    property var values: ["dark", "light", "accent"]
                    Component.onCompleted: {
                        const v = String(page.draft.theme || "dark")
                        splashTheme.currentIndex = v === "light" ? 1 : v === "accent" ? 2 : 0
                    }
                    onActivated: function(index) {
                        page.draft.theme = splashTheme.values[index]
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashLayout")
                glyphName: "overview"
                tone: "#d66ba0"

                DuxCombo {
                    id: splashLayout
                    Layout.preferredWidth: 200
                    style: page.style
                    model: [page.tr.t("layoutCenter"), page.tr.t("layoutMinimal"),
                            page.tr.t("layoutBottom"), page.tr.t("layoutBrand")]
                    property var values: ["center", "minimal", "bottom", "brand"]
                    Component.onCompleted: {
                        const v = String(page.draft.layout || "center")
                        splashLayout.currentIndex = v === "minimal" ? 1 :
                            v === "bottom" ? 2 : v === "brand" ? 3 : 0
                    }
                    onActivated: function(index) {
                        page.draft.layout = splashLayout.values[index]
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("accent")
                glyphName: "palette"
                tone: "#9a6dd0"

                DuxField {
                    id: accentField
                    Layout.preferredWidth: 200
                    style: page.style
                    text: page.draft.accent || ""
                    onEditingFinished: page.draft.accent = text
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashBrand")
                glyphName: "text_fields"
                tone: "#3fa8a0"

                DuxField {
                    id: titleField
                    Layout.preferredWidth: 260
                    style: page.style
                    text: page.draft.title || ""
                    onEditingFinished: page.draft.title = text
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashSecondary")
                glyphName: "text_fields"
                tone: "#3fa8a0"
                visible: !page.isBrand

                DuxField {
                    id: messageField
                    Layout.preferredWidth: 260
                    style: page.style
                    text: page.draft.message || ""
                    onEditingFinished: page.draft.message = text
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("duration")
                glyphName: "schedule"
                tone: "#d9a83c"

                DuxNumberStepper {
                    style: page.style
                    value: Number(page.draft.duration) || 1800
                    minimum: 200
                    maximum: 15000
                    step: 100
                    suffix: " ms"
                    onRequested: function(next) {
                        page.draft.duration = next
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashLogoPath")
                glyphName: "splash"
                tone: "#9a6dd0"

                DuxField {
                    id: logoField
                    Layout.preferredWidth: 260
                    style: page.style
                    text: page.draft.logo || ""
                    onEditingFinished: page.draft.logo = text
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashLogoPick")
                glyphName: "splash"
                tone: "#9a6dd0"
                visible: (page.prefs.logoDistro || "") !== "" ||
                         (page.prefs.logoDux || "") !== ""

                RowLayout {
                    spacing: 8
                    DuxButton {
                        style: page.style
                        variant: "outlined"
                        glyphName: "image"
                        text: page.tr.t("logoDistro")
                        visible: (page.prefs.logoDistro || "") !== ""
                        enabled: !companion.busy
                        onClicked: page.draft.logo = String(page.prefs.logoDistro)
                    }
                    DuxButton {
                        style: page.style
                        variant: "outlined"
                        glyphName: "image"
                        text: page.tr.t("logoDux")
                        visible: (page.prefs.logoDux || "") !== ""
                        enabled: !companion.busy
                        onClicked: page.draft.logo = String(page.prefs.logoDux)
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashFont")
                glyphName: "text_fields"
                tone: "#3fa8a0"

                DuxField {
                    id: fontField
                    Layout.preferredWidth: 200
                    style: page.style
                    text: page.draft.font || ""
                    onEditingFinished: page.draft.font = text
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashBackground")
                glyphName: "palette"
                tone: "#9a6dd0"

                DuxField {
                    id: bgColorField
                    Layout.preferredWidth: 200
                    style: page.style
                    text: page.draft.bgColor || ""
                    onEditingFinished: page.draft.bgColor = text
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashTextColor")
                glyphName: "palette"
                tone: "#9a6dd0"

                DuxField {
                    id: textColorField
                    Layout.preferredWidth: 200
                    style: page.style
                    text: page.draft.textColor || ""
                    onEditingFinished: page.draft.textColor = text
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashIndicator")
                glyphName: "refresh"
                tone: "#43a866"
                visible: !page.isBrand && !page.isBottom

                DuxCombo {
                    id: splashIndicator
                    Layout.preferredWidth: 200
                    style: page.style
                    model: [page.tr.t("indicatorBar"), page.tr.t("indicatorSpinner"),
                            page.tr.t("indicatorNone")]
                    property var values: ["bar", "spinner", "none"]
                    Component.onCompleted: {
                        const v = String(page.draft.indicator || "bar")
                        splashIndicator.currentIndex = v === "spinner" ? 1 :
                            v === "none" ? 2 : 0
                    }
                    onActivated: function(index) {
                        page.draft.indicator = splashIndicator.values[index]
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashIndicatorColor")
                glyphName: "palette"
                tone: "#9a6dd0"

                DuxField {
                    id: indicatorColorField
                    Layout.preferredWidth: 200
                    style: page.style
                    text: page.draft.indicatorColor || ""
                    onEditingFinished: page.draft.indicatorColor = text
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashSpinnerStyle")
                glyphName: "refresh"
                tone: "#43a866"
                visible: page.isBrand ||
                         (!page.isBottom &&
                          String(page.draft.indicator || "") === "spinner")

                DuxCombo {
                    id: spinnerStyleCombo
                    Layout.preferredWidth: 200
                    style: page.style
                    model: [page.tr.t("spinnerArc"), page.tr.t("spinnerDots"),
                            page.tr.t("spinnerPulse")]
                    property var values: ["arc", "dots", "pulse"]
                    Component.onCompleted: {
                        const v = String(page.draft.spinnerStyle || "arc")
                        spinnerStyleCombo.currentIndex =
                            v === "dots" ? 1 : v === "pulse" ? 2 : 0
                    }
                    onActivated: function(index) {
                        page.draft.spinnerStyle = spinnerStyleCombo.values[index]
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashLogoSize")
                subtitle: page.tr.t("logoSizeAuto")
                glyphName: "splash"
                tone: "#9a6dd0"

                DuxNumberStepper {
                    style: page.style
                    value: Number(page.draft.logoSize) || 0
                    minimum: 0
                    maximum: 256
                    step: 8
                    suffix: " px"
                    onRequested: function(next) {
                        page.draft.logoSize = next
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashDuxLogoSize")
                subtitle: page.tr.t("logoSizeAuto")
                glyphName: "splash"
                tone: "#9a6dd0"
                visible: page.isBrand

                DuxNumberStepper {
                    style: page.style
                    value: Number(page.draft.duxLogoSize) || 0
                    minimum: 0
                    maximum: 256
                    step: 4
                    suffix: " px"
                    onRequested: function(next) {
                        page.draft.duxLogoSize = next
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashShowVersion")
                glyphName: "version"
                tone: "#8d9bb5"
                last: true

                DuxSwitch {
                    style: page.style
                    checked: page.draft.showVersion === true
                    onToggled: function(desired) {
                        page.draft.showVersion = desired
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.topMargin: -8
            text: page.tr.t("splashNotice")
            font.family: page.style ? page.style.fontFamily : ""
            font.pixelSize: 12
            color: page.style ? page.style.onSurfaceVariant : "#777777"
            wrapMode: Text.Wrap
        }

        SectionLabel {
            Layout.fillWidth: true
            visible: page.info.available
            style: page.style
            text: page.tr.t("splashDetected")
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: page.style ? page.style.cardGap : 20
            visible: page.info.available

            SettingsGroup {
                Layout.fillWidth: true
                style: page.style

                SettingRow {
                    canStack: false
                    style: page.style
                    title: page.tr.t("splashSource")
                    subtitle: page.info.configName || ""
                    glyphName: "splash"
                    tone: "#9a6dd0"
                    Label {
                        Layout.alignment: Qt.AlignVCenter
                        Layout.fillWidth: true
                        text: page.info.path || ""
                        font.pixelSize: 12
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        wrapMode: Text.WrapAnywhere
                        horizontalAlignment: Text.AlignRight
                    }
                }

                SettingRow {
                    canStack: false
                    style: page.style
                    title: page.tr.t("splashBrand")
                    glyphName: "status"
                    tone: "#8d9bb5"
                    Label {
                        Layout.alignment: Qt.AlignVCenter
                        Layout.fillWidth: true
                        text: page.info.brand || "-"
                        font.pixelSize: 13
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        wrapMode: Text.Wrap
                        horizontalAlignment: Text.AlignRight
                    }
                }

                SettingRow {
                    canStack: false
                    id: activeLogoRow
                    style: page.style
                    title: page.tr.t("splashActiveLogo")
                    glyphName: "splash"
                    tone: "#9a6dd0"
                    Label {
                        Layout.alignment: Qt.AlignVCenter
                        Layout.fillWidth: true
                        text: page.info.logo || "-"
                        font.pixelSize: 11
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        elide: Text.ElideMiddle
                        horizontalAlignment: activeLogoRow.stacked ? Text.AlignLeft : Text.AlignRight
                    }
                }

                SettingRow {
                    canStack: false
                    style: page.style
                    title: page.tr.t("splashFooterLogo")
                    glyphName: "splash"
                    tone: "#9a6dd0"
                    last: true
                    Label {
                        Layout.alignment: Qt.AlignVCenter
                        Layout.fillWidth: true
                        text: page.info.footerLogo || "-"
                        font.pixelSize: 11
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        wrapMode: Text.WrapAnywhere
                        horizontalAlignment: Text.AlignRight
                    }
                }
            }

            SettingsGroup {
                Layout.fillWidth: true
                style: page.style

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashBackground")
                    glyphName: "palette"
                    tone: "#9a6dd0"
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.maximumWidth: 420
                        Layout.alignment: Qt.AlignVCenter
                        spacing: 8
                        Rectangle {
                            Layout.preferredWidth: 16
                            Layout.preferredHeight: 16
                            radius: 8
                            color: page.info.background || "#000000"
                            border.width: 1
                            border.color: page.style ? page.style.borderColor : "#cccccc"
                        }
                        Label {
                            Layout.maximumWidth: 300
                            text: page.info.background || "-"
                            font.pixelSize: 13
                            color: page.style ? page.style.onSurfaceVariant : "#777777"
                            elide: Text.ElideMiddle
                        }
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashActiveText")
                    glyphName: "text_fields"
                    tone: "#3fa8a0"
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.maximumWidth: 420
                        Layout.alignment: Qt.AlignVCenter
                        spacing: 8
                        Rectangle {
                            Layout.preferredWidth: 16
                            Layout.preferredHeight: 16
                            radius: 8
                            color: page.info.textColor || "#ffffff"
                            border.width: 1
                            border.color: page.style ? page.style.borderColor : "#cccccc"
                        }
                        Label {
                            Layout.maximumWidth: 300
                            text: page.info.textColor || "-"
                            font.pixelSize: 13
                            color: page.style ? page.style.onSurfaceVariant : "#777777"
                            elide: Text.ElideMiddle
                        }
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashActiveFont")
                    glyphName: "text_fields"
                    tone: "#3fa8a0"
                    Label {
                        Layout.fillWidth: true
                        Layout.maximumWidth: 420
                        horizontalAlignment: Text.AlignRight
                        Layout.alignment: Qt.AlignVCenter
                        text: page.info.fontFamily || "-"
                        font.pixelSize: 13
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        elide: Text.ElideMiddle
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashSpinner")
                    subtitle: [page.info.spinnerTrack, page.info.spinnerActive].filter(Boolean).join(" → ")
                    glyphName: "refresh"
                    tone: "#43a866"
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.maximumWidth: 420
                        Layout.alignment: Qt.AlignVCenter
                        spacing: 12
                        Label {
                            text: (page.info.spinnerWidth || "-") + " px"
                            font.pixelSize: 12
                            color: page.style ? page.style.onSurfaceVariant : "#777777"
                        }
                        Label {
                            text: (page.info.spinnerInterval || "-") + " ms"
                            font.pixelSize: 12
                            color: page.style ? page.style.onSurfaceVariant : "#777777"
                        }
                        Label {
                            text: (page.info.spinnerStep || "-") + "°"
                            font.pixelSize: 12
                            color: page.style ? page.style.onSurfaceVariant : "#777777"
                        }
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashTimeout")
                    glyphName: "schedule"
                    tone: "#d9a83c"
                    Label {
                        Layout.fillWidth: true
                        Layout.maximumWidth: 420
                        horizontalAlignment: Text.AlignRight
                        Layout.alignment: Qt.AlignVCenter
                        text: (page.info.timeoutMs || "-") + " ms"
                        font.pixelSize: 13
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        elide: Text.ElideMiddle
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashExitOnReady")
                    glyphName: "check"
                    tone: "#43a866"
                    Label {
                        Layout.fillWidth: true
                        Layout.maximumWidth: 420
                        horizontalAlignment: Text.AlignRight
                        Layout.alignment: Qt.AlignVCenter
                        text: page.boolText(page.info.exitOnReady)
                        font.pixelSize: 13
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        elide: Text.ElideMiddle
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashVersionCmd")
                    glyphName: "version"
                    tone: "#8d9bb5"
                    last: true
                    Label {
                        Layout.fillWidth: true
                        Layout.maximumWidth: 420
                        horizontalAlignment: Text.AlignRight
                        Layout.alignment: Qt.AlignVCenter
                        text: page.boolText(page.info.versionFromCommand)
                        font.pixelSize: 13
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        elide: Text.ElideMiddle
                    }
                }
            }

        }

        Label {
            Layout.fillWidth: true
            visible: page.info.available || page.companionSplashAvailable
            text: page.tr.t("splashPreviewHint")
            font.pixelSize: 12
            color: page.style ? page.style.onSurfaceVariant : "#777777"
            wrapMode: Text.Wrap
        }

        ButtonBar {
            visible: page.info.available || page.companionSplashAvailable
            spacing: page.style ? page.style.spacingM : 12

            DuxButton {
                style: page.style
                accent: true
                glyphName: "check"
                text: page.tr.t("saveSplash")
                enabled: !companion.busy
                onClicked: page.applyDraft()
            }

            DuxButton {
                style: page.style
                glyphName: "splash"
                text: page.tr.t("previewSplash")
                enabled: (page.info.available || page.companionSplashAvailable) &&
                         !companion.busy
                onClicked: companion.previewSplash(page.draft)
            }

            DuxButton {
                style: page.style
                glyphName: "reset"
                text: page.tr.t("resetSplash")
                enabled: !companion.busy
                onClicked: companion.resetSplashPrefs()
            }

            DuxButton {
                style: page.style
                glyphName: "download"
                text: page.tr.t("useDetectedSplash")
                visible: page.info.available
                enabled: !companion.busy
                onClicked: page.useDetectedSplash()
            }
        }

        SectionLabel {
            Layout.fillWidth: true
            visible: !page.info.available
            style: page.style
            text: page.tr.t("splashMissing")
        }
    }
}
