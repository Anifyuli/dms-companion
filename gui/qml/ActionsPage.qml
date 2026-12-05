import QtQuick
import QtQuick.Layouts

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
            titleKey: "actions"
            hint: page.tr.t("actionsHint")
        }

        ButtonBar {
            DuxButton {
                style: page.style
                variant: "outlined"
                glyphName: "refresh"
                text: page.tr.t("refresh")
                enabled: !companion.busy
                onClicked: companion.refresh()
            }
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("flatpakTitle")
                description: page.tr.t("flatpakDesc")
                glyphName: "flatpak"
                statusKey: "icons"
                command: ["flatpak-icons", "apply"]
                daemonUnit: "dms-companion-icons.service"
            }

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("loTitle")
                description: page.tr.t("loDesc")
                glyphName: "libreoffice"
                statusKey: "libreoffice-icons"
                command: ["libreoffice-icons", "apply"]
                daemonUnit: "dms-companion-libreoffice-icons.service"
            }

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("papirusTitle")
                description: page.tr.t("papirusDesc")
                glyphName: "palette"
                statusKey: "papirus-icons"
                command: ["papirus-icons", "apply"]
                detached: true
                daemonUnit: "dms-companion-papirus-icons.service"
            }

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("shellPatchTitle")
                description: page.tr.t("shellPatchDesc")
                glyphName: "rule"
                valueKey: "dms.shell.patched"
                command: ["shell", "apply"]
            }

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("kittyTitle")
                description: page.tr.t("kittyDesc")
                glyphName: "kitty"
                statusKey: "kitty"
                command: ["kitty", "apply"]
                daemonUnit: "dms-companion-kitty.service"
            }

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("kvantumTitle")
                description: page.tr.t("kvantumDesc")
                glyphName: "kvantum"
                statusKey: "kvantum"
                command: ["kvantum", "apply"]
                daemonUnit: "dms-companion-kvantum.service"
            }

            ActionRow {
                style: page.style
                tr: page.tr
                title: page.tr.t("btTitle")
                description: page.tr.t("btDesc")
                glyphName: "bluetooth"
                statusKey: "bluetooth"
                valueKey: "bluetooth.power"
                toggleCommand: ["bluetooth", "toggle"]
                powerSwitch: true
                showServiceStatus: true
                daemonUnit: "dms-companion-bluetooth.service"
                last: true
            }
        }
    }
}
