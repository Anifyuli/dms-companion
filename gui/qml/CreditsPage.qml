import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: page

    property var style
    property var tr

    SettingsPane {
        anchors.fill: parent
        style: page.style

        PageTitle {
            style: page.style
            tr: page.tr
            titleKey: "creditsTitle"
            hint: page.tr.t("creditsDesc")
        }

        Label {
            Layout.fillWidth: true
            text: page.tr.t("creditsMade")
            font.family: page.style ? page.style.fontFamily : ""
            font.pixelSize: 12
            color: page.style ? page.style.onSurfaceVariant : "#cac4cf"
        }

        SettingsGroup {
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("creditsApp")
                glyphName: "overview"

                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: page.tr.t("appTitle")
                    font.family: page.style ? page.style.fontFamily : ""
                    font.pixelSize: 13
                    color: page.style ? page.style.onSurfaceVariant : "#cac4cf"
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("creditsLicense")
                glyphName: "check"

                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: page.tr.t("creditsLicenseText")
                    font.family: page.style ? page.style.monoFontFamily : "monospace"
                    font.pixelSize: 13
                    color: page.style ? page.style.onSurfaceVariant : "#cac4cf"
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("creditsContributors")
                glyphName: "actions"
                last: true

                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: page.tr.t("creditsThanks")
                    font.family: page.style ? page.style.fontFamily : ""
                    font.pixelSize: 13
                    color: page.style ? page.style.onSurfaceVariant : "#cac4cf"
                    elide: Text.ElideRight
                    Layout.maximumWidth: 380
                }
            }
        }
    }
}
