import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: page

    property var style
    property var tr
    property var shortcuts: companion.guiShortcuts
    property var binds: companion.niriBinds
    property var shortcutKeys: ["open", "refresh", "apply", "bluetooth"]

    function shortcutLabel(key) {
        if (key === "open") return page.tr.t("openGui")
        if (key === "refresh") return page.tr.t("refreshGui")
        if (key === "apply") return page.tr.t("applyGui")
        return page.tr.t("btGui")
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        SectionLabel {
            Layout.fillWidth: true
            style: page.style
            text: page.tr.t("shortcutsTitle")
            hint: page.tr.t("shortcutsDesc")
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            Repeater {
                model: page.shortcutKeys

                SettingRow {
                    style: page.style
                    title: page.shortcutLabel(modelData)
                    glyphName: "inputs"
                    last: index === page.shortcutKeys.length - 1
                    DuxField {
                        Layout.preferredWidth: 180
                        style: page.style
                        text: page.shortcuts[modelData] || ""
                        onEditingFinished: companion.setGuiShortcut(modelData, text)
                    }
                }
            }
        }

        SectionLabel {
            Layout.fillWidth: true
            Layout.topMargin: page.style ? page.style.spacingS : 8
            style: page.style
            text: page.tr.t("bindsTitle")
            hint: page.tr.t("bindsDesc")
        }

        SettingsGroup {
            Layout.fillWidth: true
            style: page.style

            SettingRow {
                style: page.style
                title: page.tr.t("niriNext")
                glyphName: "binds"
                DuxField {
                    Layout.preferredWidth: 180
                    style: page.style
                    text: page.binds.next || ""
                    onEditingFinished: companion.setNiriBind("next", text)
                }
            }

            SettingRow {
                style: page.style
                title: page.tr.t("niriPrev")
                glyphName: "binds"
                DuxField {
                    Layout.preferredWidth: 180
                    style: page.style
                    text: page.binds.prev || ""
                    onEditingFinished: companion.setNiriBind("prev", text)
                }
            }

            SettingRow {
                style: page.style
                title: ""
                last: true
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: page.tr.t("sourceOfTruth")
                    font.pixelSize: 11
                    color: page.style ? page.style.onSurfaceVariant : "#777777"
                    elide: Text.ElideRight
                    Layout.maximumWidth: 420
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: page.style ? page.style.spacingM : 12
            Item { Layout.fillWidth: true }
            DuxButton {
                style: page.style
                variant: "outlined"
                text: page.tr.t("validation")
                enabled: !companion.busy
                onClicked: companion.run(["panel", "status"])
            }
        }
    }
}
