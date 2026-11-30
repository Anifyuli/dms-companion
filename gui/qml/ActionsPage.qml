import QtQuick 2.15
import QtQuick.Layouts 1.15

Item {
    id: page

    property var style
    property var tr

    SettingsPane {
        anchors.fill: parent
        style: page.style

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("actions")
            hint: page.tr.t("actionsHint")
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("flatpakTitle")
                description: page.tr.t("flatpakDesc")
                statusKey: "icons"
                command: ["flatpak-icons", "apply"]
                daemonUnit: "dms-companion-icons.service"
            }

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("loTitle")
                description: page.tr.t("loDesc")
                statusKey: "libreoffice"
                command: ["libreoffice-icons", "apply"]
                daemonUnit: "dms-companion-libreoffice-icons.service"
            }

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("kittyTitle")
                description: page.tr.t("kittyDesc")
                statusKey: "kitty"
                command: ["kitty", "apply"]
                daemonUnit: "dms-companion-kitty.service"
            }

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("kvantumTitle")
                description: page.tr.t("kvantumDesc")
                statusKey: "kvantum"
                command: ["kvantum", "apply"]
                daemonUnit: "dms-companion-kvantum.service"
            }

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("btTitle")
                description: page.tr.t("btDesc")
                statusKey: "bluetooth"
                toggleCommand: ["bluetooth", "toggle"]
                daemonUnit: "dms-companion-bluetooth.service"
                last: true
            }
        }
    }
}
