import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: page

    property var style
    property var tr

    function modeText() {
        const mode = companion.status.mode || "";
        if (mode === "dark") return page.tr.t("dark");
        if (mode === "light") return page.tr.t("light");
        return page.tr.t("unknown");
    }

    function powerText() {
        const value = companion.status["bluetooth.power"];
        if (value === "true") return page.tr.t("on");
        if (value === "false") return page.tr.t("off");
        return page.tr.t("unknown");
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("status")
            hint: page.tr.t("statusHint")
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("mode")
                glyphName: "status"
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: page.modeText()
                    font.pixelSize: 13
                    color: page.style ? page.style.onSurfaceVariant : "#777777"
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("dmsTheme")
                glyphName: "splash"
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: (companion.dmsTheme.name || "DMS") + " · " +
                          (companion.dmsTheme.accent || "") + " · " +
                          (companion.dmsTheme.flavor || "")
                    font.pixelSize: 13
                    color: page.style ? page.style.onSurfaceVariant : "#777777"
                    elide: Text.ElideRight
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("bluetooth")
                subtitle: page.tr.t("btDesc")
                glyphName: "inputs"
                last: true
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: page.powerText()
                    font.pixelSize: 13
                    color: page.style ? page.style.onSurfaceVariant : "#777777"
                }
            }
        }
    }
}
