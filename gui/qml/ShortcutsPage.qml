import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: page

    property var style
    property var tr
    property var shortcuts: companion.guiShortcuts
    property var shortcutKeys: ["open", "refresh", "apply", "bluetooth"]

    function glyphFor(key) {
        if (key === "open") return "overview"
        if (key === "refresh") return "refresh"
        if (key === "apply") return "actions"
        return "bluetooth"
    }

    function shortcutLabel(key) {
        if (key === "open") return page.tr.t("openGui")
        if (key === "refresh") return page.tr.t("refreshGui")
        if (key === "apply") return page.tr.t("applyGui")
        return page.tr.t("btGui")
    }

    SettingsPane {
        anchors.fill: parent
        style: page.style

        PageTitle {
            style: page.style
            tr: page.tr
            titleKey: "shortcutsTitle"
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
                    glyphName: page.glyphFor(modelData)
                    last: index === page.shortcutKeys.length - 1
                    DuxKeyCapture {
                        style: page.style
                        tr: page.tr
                        combo: page.shortcuts[modelData] || ""
                        allowClear: true
                        onCaptured: companion.setGuiShortcut(modelData, sequence)
                        onCleared: companion.clearGuiShortcut(modelData)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: page.style ? page.style.spacingM : 12
            Item { Layout.fillWidth: true }
            DuxButton {
                style: page.style
                variant: "tonal"
                text: page.tr.t("validation")
                enabled: !companion.busy
                onClicked: companion.validateShortcuts()
            }
        }
    }
}
