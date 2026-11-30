import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: page

    property var style
    property var tr
    property var info: companion.splashInfo

    function boolText(value) {
        return value ? page.tr.t("on") : page.tr.t("off")
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("splashTitle")
            hint: page.tr.t("splashDesc")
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
                    title: page.tr.t("splashLogo")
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
                    title: page.tr.t("splashTextColor")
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
                    title: page.tr.t("splashFont")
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

            RowLayout {
                Layout.fillWidth: true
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
                    accent: true
                    glyphName: "splash"
                    text: page.tr.t("previewSplash")
                    enabled: page.info.available && !companion.busy
                    onClicked: companion.previewSplash()
                }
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
