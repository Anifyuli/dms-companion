import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: page

    property var style
    property var tr
    property var info: companion.splashInfo
    property var prefs: companion.splashPrefs
    readonly property bool companionSplashAvailable:
        companion.splashPrefs.splashAvailable === true

    function boolText(value) {
        return value ? page.tr.t("on") : page.tr.t("off")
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
                glyphName: "splash"

                DuxSwitch {
                    checked: page.prefs.enabled === true || page.prefs.enabled === "true"
                    onToggled: function(desired) {
                        companion.setSplashPref("enabled", desired ? "true" : "false")
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("theme")
                glyphName: "palette"

                DuxCombo {
                    id: splashTheme
                    Layout.preferredWidth: 200
                    style: page.style
                    model: [page.tr.t("dark"), page.tr.t("light"), page.tr.t("accent")]
                    property var values: ["dark", "light", "accent"]
                    Component.onCompleted: {
                        const v = String(page.prefs.theme || "dark")
                        splashTheme.currentIndex = v === "light" ? 1 : v === "accent" ? 2 : 0
                    }
                    onActivated: function(index) {
                        companion.setSplashPref("theme", splashTheme.values[index])
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashLayout")
                glyphName: "overview"

                DuxCombo {
                    id: splashLayout
                    Layout.preferredWidth: 200
                    style: page.style
                    model: [page.tr.t("layoutCenter"), page.tr.t("layoutMinimal"),
                            page.tr.t("layoutBottom"), page.tr.t("layoutBrand")]
                    property var values: ["center", "minimal", "bottom", "brand"]
                    Component.onCompleted: {
                        const v = String(page.prefs.layout || "center")
                        splashLayout.currentIndex = v === "minimal" ? 1 :
                            v === "bottom" ? 2 : v === "brand" ? 3 : 0
                    }
                    onActivated: function(index) {
                        companion.setSplashPref("layout", splashLayout.values[index])
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("accent")
                glyphName: "palette"

                DuxField {
                    id: accentField
                    Layout.preferredWidth: 200
                    style: page.style
                    text: page.prefs.accent || ""
                    onEditingFinished: companion.setSplashPref("accent", text)
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashScreenTitle")
                glyphName: "status"

                DuxField {
                    id: titleField
                    Layout.preferredWidth: 260
                    style: page.style
                    text: page.prefs.title || ""
                    onEditingFinished: companion.setSplashPref("title", text)
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("message")
                glyphName: "status"

                DuxField {
                    id: messageField
                    Layout.preferredWidth: 260
                    style: page.style
                    text: page.prefs.message || ""
                    onEditingFinished: companion.setSplashPref("message", text)
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("duration")
                glyphName: "status"

                DuxNumberStepper {
                    style: page.style
                    value: Number(page.prefs.duration) || 1800
                    minimum: 200
                    maximum: 15000
                    step: 100
                    suffix: " ms"
                    onRequested: function(next) {
                        companion.setSplashPref("duration", String(next))
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashLogo")
                glyphName: "splash"

                DuxField {
                    id: logoField
                    Layout.preferredWidth: 260
                    style: page.style
                    text: page.prefs.logo || ""
                    onEditingFinished: companion.setSplashPref("logo", text)
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashLogoPick")
                glyphName: "splash"
                visible: (page.prefs.logoDistro || "") !== "" ||
                         (page.prefs.logoDux || "") !== ""

                RowLayout {
                    spacing: 8
                    DuxButton {
                        style: page.style
                        text: page.tr.t("logoDistro")
                        visible: (page.prefs.logoDistro || "") !== ""
                        enabled: !companion.busy
                        onClicked: companion.setSplashPref("logo", String(page.prefs.logoDistro))
                    }
                    DuxButton {
                        style: page.style
                        text: page.tr.t("logoDux")
                        visible: (page.prefs.logoDux || "") !== ""
                        enabled: !companion.busy
                        onClicked: companion.setSplashPref("logo", String(page.prefs.logoDux))
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashFont")
                glyphName: "status"

                DuxField {
                    id: fontField
                    Layout.preferredWidth: 200
                    style: page.style
                    text: page.prefs.font || ""
                    onEditingFinished: companion.setSplashPref("font", text)
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashBgColor")
                glyphName: "palette"

                DuxField {
                    id: bgColorField
                    Layout.preferredWidth: 200
                    style: page.style
                    text: page.prefs.bgColor || ""
                    onEditingFinished: companion.setSplashPref("bgColor", text)
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("splashTextColor")
                glyphName: "palette"
                last: true

                DuxField {
                    id: textColorField
                    Layout.preferredWidth: 200
                    style: page.style
                    text: page.prefs.textColor || ""
                    onEditingFinished: companion.setSplashPref("textColor", text)
                }
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.topMargin: -8
            text: page.tr.t("splashNotice")
            font.family: page.style ? page.style.fontFamily : "Noto Sans"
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
                    style: page.style
                    title: page.tr.t("splashSource")
                    subtitle: page.info.configName || ""
                    glyphName: "splash"
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: page.info.path || ""
                        font.pixelSize: 12
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        elide: Text.ElideMiddle
                        Layout.maximumWidth: 380
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashBrand")
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: page.info.brand || "-"
                        font.pixelSize: 13
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashActiveLogo")
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: page.info.logo || "-"
                        font.pixelSize: 11
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        elide: Text.ElideMiddle
                        Layout.maximumWidth: 380
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashFooterLogo")
                    last: true
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: page.info.footerLogo || "-"
                        font.pixelSize: 11
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                        elide: Text.ElideMiddle
                        Layout.maximumWidth: 380
                    }
                }
            }

            SettingsGroup {
                Layout.fillWidth: true
                style: page.style

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashBackground")
                    RowLayout {
                        anchors.verticalCenter: parent.verticalCenter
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
                            text: page.info.background || "-"
                            font.pixelSize: 13
                            color: page.style ? page.style.onSurfaceVariant : "#777777"
                        }
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashActiveText")
                    RowLayout {
                        anchors.verticalCenter: parent.verticalCenter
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
                            text: page.info.textColor || "-"
                            font.pixelSize: 13
                            color: page.style ? page.style.onSurfaceVariant : "#777777"
                        }
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashActiveFont")
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: page.info.fontFamily || "-"
                        font.pixelSize: 13
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashSpinner")
                    subtitle: [page.info.spinnerTrack, page.info.spinnerActive].filter(Boolean).join(" → ")
                    glyphName: "status"
                    RowLayout {
                        anchors.verticalCenter: parent.verticalCenter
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
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: (page.info.timeoutMs || "-") + " ms"
                        font.pixelSize: 13
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashExitOnReady")
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: page.boolText(page.info.exitOnReady)
                        font.pixelSize: 13
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                    }
                }

                SettingRow {
                    style: page.style
                    title: page.tr.t("splashVersionCmd")
                    last: true
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        text: page.boolText(page.info.versionFromCommand)
                        font.pixelSize: 13
                        color: page.style ? page.style.onSurfaceVariant : "#777777"
                    }
                }
            }

        }

        RowLayout {
            Layout.fillWidth: true
            visible: page.info.available || page.companionSplashAvailable
            spacing: page.style ? page.style.spacingM : 12

            Label {
                Layout.fillWidth: true
                text: page.tr.t("splashPreviewHint")
                font.pixelSize: 12
                color: page.style ? page.style.onSurfaceVariant : "#777777"
                wrapMode: Text.Wrap
            }

            DuxButton {
                style: page.style
                text: page.tr.t("resetSplash")
                enabled: !companion.busy
                onClicked: companion.resetSplashPrefs()
            }

            DuxButton {
                style: page.style
                accent: true
                glyphName: "splash"
                text: page.tr.t("previewSplash")
                enabled: (page.info.available || page.companionSplashAvailable) &&
                         !companion.busy
                onClicked: companion.previewSplash()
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
