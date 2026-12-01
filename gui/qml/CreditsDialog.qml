import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Popup {
    id: dialog

    property var style
    property var tr

    anchors.centerIn: parent
    width: 460
    height: Math.min(creditsColumn.implicitHeight + 48, 560)
    padding: 0
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        radius: dialog.style ? dialog.style.radiusL : 16
        color: dialog.style ? dialog.style.rowColor : "#211f24"
        border.color: dialog.style ? dialog.style.dividerColor : "#49454f"
        border.width: 1
    }

    ColumnLayout {
        id: creditsColumn
        anchors.fill: parent
        anchors.margins: 24
        spacing: dialog.style ? dialog.style.spacingM : 12

        RowLayout {
            Layout.fillWidth: true
            spacing: dialog.style ? dialog.style.spacingM : 12

            Rectangle {
                Layout.preferredWidth: 40
                Layout.preferredHeight: 40
                radius: 20
                color: dialog.style ? dialog.style.groupCircle("appearance") : "#36343a"

                DuxIcon {
                    anchors.centerIn: parent
                    name: "status"
                    size: dialog.style ? dialog.style.iconSize : 20
                    color: dialog.style ? dialog.style.primary : "#8ab4f8"
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    text: dialog.tr.t("appTitle")
                    font.family: dialog.style ? dialog.style.fontFamily : ""
                    font.pixelSize: 16
                    font.weight: Font.Medium
                    color: dialog.style ? dialog.style.onSurface : "#e6e0e9"
                }

                Label {
                    text: dialog.tr.t("creditsDesc")
                    font.family: dialog.style ? dialog.style.fontFamily : ""
                    font.pixelSize: 12
                    color: dialog.style ? dialog.style.onSurfaceVariant : "#cac4cf"
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }
            }

            DuxWindowButton {
                style: dialog.style
                glyphName: "close"
                muted: true
                Accessible.name: dialog.tr.t("closeWindow")
                onClicked: dialog.close()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: dialog.style ? dialog.style.dividerColor : "#49454f"
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: creditsBody.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: creditsBody
                width: parent.width
                spacing: dialog.style ? dialog.style.spacingS : 8

                Label {
                    Layout.fillWidth: true
                    text: dialog.tr.t("creditsAbout")
                    font.family: dialog.style ? dialog.style.fontFamily : ""
                    font.pixelSize: 13
                    color: dialog.style ? dialog.style.onSurfaceVariant : "#cac4cf"
                    wrapMode: Text.Wrap
                }

                Label {
                    Layout.fillWidth: true
                    text: dialog.tr.t("appTitle") + " — " + dialog.tr.t("creditsAuthor") +
                          "\n" + dialog.tr.t("creditsStack") + "\n" +
                          dialog.tr.t("creditsLicenseText") + "\n" +
                          dialog.tr.t("creditsThanks")
                    font.family: dialog.style ? dialog.style.fontFamily : ""
                    font.pixelSize: 13
                    color: dialog.style ? dialog.style.onSurface : "#e6e0e9"
                    wrapMode: Text.Wrap
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: dialog.style ? dialog.style.spacingM : 12

            Item { Layout.fillWidth: true }

            DuxButton {
                style: dialog.style
                accent: true
                text: dialog.tr.t("closeWindow")
                onClicked: dialog.close()
            }
        }
    }
}
