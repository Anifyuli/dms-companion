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
            text: page.tr.t("creditsAbout")
            font.family: page.style ? page.style.fontFamily : ""
            font.pixelSize: 13
            color: page.style ? page.style.onSurfaceVariant : "#cac4cf"
            wrapMode: Text.Wrap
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
                title: page.tr.t("creditsAuthor")
                glyphName: "actions"
                last: true

                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Anifyuli"
                    font.family: page.style ? page.style.fontFamily : ""
                    font.pixelSize: 13
                    color: page.style ? page.style.onSurfaceVariant : "#cac4cf"
                }
            }
        }

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("creditsTech")
        }

        Label {
            Layout.fillWidth: true
            text: page.tr.t("creditsStack")
            font.family: page.style ? page.style.fontFamily : ""
            font.pixelSize: 13
            color: page.style ? page.style.onSurfaceVariant : "#cac4cf"
            wrapMode: Text.Wrap
        }

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("creditsLicense")
        }

        SettingsGroup {
            style: page.style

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
