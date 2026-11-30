import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: page

    property var style
    property var tr

    readonly property var status: companion.status
    readonly property var modules: [
        { key: "icons", nameKey: "modIcons" },
        { key: "libreoffice-icons", nameKey: "modLoIcons" },
        { key: "kitty", nameKey: "modKitty" },
        { key: "kvantum", nameKey: "modKvantum" },
        { key: "bluetooth", nameKey: "modBtService" }
    ]

    function stateValue(key, suffix) {
        return String(page.status[key + "." + suffix] || "")
    }

    function isRunning(key) {
        return page.stateValue(key, "active") === "active"
    }

    function stateColor(active) {
        return active
               ? (page.style ? page.style.primary : "#8ab4f8")
               : (page.style ? page.style.alpha(page.style.onSurfaceVariant, 0.5)
                             : "#666666")
    }

    function stateText(key) {
        return page.isRunning(key) ? page.tr.t("active") : page.tr.t("inactive")
    }

    function enabledText(key) {
        return page.stateValue(key, "enabled") === "enabled"
               ? page.tr.t("enabled") : page.tr.t("disabled")
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        PageTitle {
            style: page.style
            tr: page.tr
            titleKey: "status"
            hint: page.tr.t("hintStatus")
        }

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("statusModules")
        }

        SettingsGroup {
            style: page.style

            Repeater {
                model: page.modules

                delegate: SettingRow {
                    required property var modelData
                    required property int index
                    style: page.style
                    title: page.tr.t(modelData.nameKey)
                    glyphName: "status"
                    last: index === page.modules.length - 1

                    RowLayout {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 8

                        Rectangle {
                            radius: 14
                            implicitWidth: svcPill.implicitWidth + 20
                            implicitHeight: 28
                            color: page.style
                                   ? page.style.alpha(page.style.primary,
                                                        page.isRunning(modelData.key) ? 0.16 : 0.08)
                                   : "#2a2a33"

                            Row {
                                id: svcPill
                                anchors.centerIn: parent
                                spacing: 6

                                Rectangle {
                                    width: 7
                                    height: 7
                                    radius: 4
                                    anchors.verticalCenter: parent.verticalCenter
                                    color: page.stateColor(page.isRunning(modelData.key))
                                }
                                Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: page.stateText(modelData.key)
                                    font.family: page.style ? page.style.fontFamily : ""
                                    font.pixelSize: 11
                                    color: page.isRunning(modelData.key)
                                           ? (page.style ? page.style.selectedText : "#d0bcff")
                                           : (page.style ? page.style.onSurfaceVariant : "#cac4cf")
                                }
                            }
                        }

                        Label {
                            anchors.verticalCenter: parent.verticalCenter
                            text: page.enabledText(modelData.key)
                            font.family: page.style ? page.style.fontFamily : ""
                            font.pixelSize: 11
                            color: page.style ? page.style.onSurfaceVariant : "#cac4cf"
                        }
                    }
                }
            }
        }

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("log")
        }

        SettingsGroup {
            style: page.style

            Item {
                Layout.fillWidth: true
                implicitHeight: 220

                Rectangle {
                    anchors.fill: parent
                    radius: page.style ? page.style.radiusS : 8
                    color: page.style ? page.style.controlNestedColor : "#1e1e24"
                }

                Flickable {
                    anchors.fill: parent
                    anchors.margins: 12
                    contentWidth: width
                    contentHeight: logText.implicitHeight
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    Text {
                        id: logText
                        width: parent.width
                        text: companion.log.length > 0 ? companion.log : "—"
                        font.family: page.style ? page.style.monoFontFamily : "monospace"
                        font.pixelSize: 11
                        color: page.style ? page.style.onSurfaceVariant : "#9a958f"
                        wrapMode: Text.Wrap
                    }
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("log")
                glyphName: "clear"
                last: true

                DuxButton {
                    style: page.style
                    text: page.tr.t("clear")
                    enabled: !companion.busy && companion.log.length > 0
                    onClicked: companion.clearLog()
                }
            }
        }
    }
}
