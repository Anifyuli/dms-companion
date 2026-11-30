import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: sidebar

    property var style
    property var tr
    property int currentIndex: 0
    property string query: ""
    signal selected(int index)

    readonly property var pages: [
        { id: "overview", titleKey: "dashboard", glyph: "overview", group: "workspace" },
        { id: "actions", titleKey: "actions", glyph: "actions", group: "workspace" },
        { id: "splash", titleKey: "splashTitle", glyph: "splash", group: "appearance" },
        { id: "panel", titleKey: "panelTitle", glyph: "panel", group: "appearance" },
        { id: "inputs", titleKey: "inputTitle", glyph: "inputs", group: "input" },
        { id: "libreoffice", titleKey: "loTitle", glyph: "libreoffice", group: "integrations" }
    ]

    readonly property var groups: [
        { key: "workspace", titleKey: "navWorkspace" },
        { key: "appearance", titleKey: "navAppearance" },
        { key: "input", titleKey: "navInput" },
        { key: "integrations", titleKey: "navIntegrations" }
    ]

    function pagesFor(groupKey) {
        const needle = query.trim().toLowerCase();
        const result = [];
        for (let i = 0; i < pages.length; ++i) {
            const page = pages[i];
            if (page.group !== groupKey) {
                continue;
            }
            const title = tr.t(page.titleKey).toLowerCase();
            if (needle.length > 0 && title.indexOf(needle) < 0 &&
                page.id.indexOf(needle) < 0) {
                continue;
            }
            result.push({ index: i, titleKey: page.titleKey, glyph: page.glyph });
        }
        return result;
    }

    function groupVisible(groupKey) {
        return pagesFor(groupKey).length > 0;
    }

    Rectangle {
        anchors.fill: parent
        color: style ? style.sidebarColor : "#141218"

        Rectangle {
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            width: 1
            color: style ? style.borderColor : "transparent"
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: style ? style.paneMargin : 12
        spacing: style ? style.spacingM : 12

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 40

            DuxField {
                anchors.fill: parent
                style: sidebar.style
                glyphName: "search"
                placeholderText: sidebar.tr.t("searchPages")
                onTextChanged: sidebar.query = text
            }
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: groupsColumn.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: groupsColumn
                width: parent.width
                spacing: sidebar.style ? sidebar.style.spacingM : 12

                Repeater {
                    model: sidebar.groups

                    ColumnLayout {
                        property var group: modelData
                        visible: sidebar.groupVisible(group.key)
                        Layout.fillWidth: true
                        spacing: sidebar.style ? sidebar.style.spacingXS : 4

                        SectionLabel {
                            Layout.fillWidth: true
                            Layout.topMargin: sidebar.style ? sidebar.style.spacingS : 8
                            style: sidebar.style
                            text: sidebar.tr.t(group.titleKey)
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            radius: sidebar.style ? sidebar.style.radiusM : 12
                            color: sidebar.style ? sidebar.style.rowColor : "#ffffff"
                            border.width: 1
                            border.color: sidebar.style ? sidebar.style.borderColor : "transparent"

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 0

                                Repeater {
                                    model: sidebar.pagesFor(group.key)

                                    Item {
                                        readonly property bool active: sidebar.currentIndex === modelData.index
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 52
                                        Accessible.role: Accessible.Button
                                        Accessible.name: sidebar.tr.t(modelData.titleKey)

                                        Rectangle {
                                            anchors.fill: parent
                                            anchors.margins: 3
                                            radius: sidebar.style ? sidebar.style.radiusM : 12
                                            color: active
                                                   ? (sidebar.style ? sidebar.style.selectedContainer : "#eaddff")
                                                   : (area.containsMouse
                                                      ? (sidebar.style ? sidebar.style.hoverColor : "#eeeeee")
                                                      : "transparent")
                                        }

                                        Rectangle {
                                            anchors.left: parent.left
                                            anchors.leftMargin: 14
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: 32
                                            height: 32
                                            radius: 16
                                            color: active && sidebar.style
                                                   ? sidebar.style.alpha(sidebar.style.primary, 0.28)
                                                   : (sidebar.style ? sidebar.style.iconCircle : "#e8def8")

                                            DuxIcon {
                                                anchors.centerIn: parent
                                                name: modelData.glyph
                                                size: 17
                                                color: active && sidebar.style
                                                       ? sidebar.style.selectedText
                                                       : (sidebar.style ? sidebar.style.primary : "#6750a4")
                                            }
                                        }

                                        Label {
                                            anchors.left: parent.left
                                            anchors.leftMargin: 56
                                            anchors.right: parent.right
                                            anchors.rightMargin: 14
                                            anchors.verticalCenter: parent.verticalCenter
                                            text: sidebar.tr.t(modelData.titleKey)
                                            font.pixelSize: 14
                                            font.weight: Font.Medium
                                            color: active && sidebar.style
                                                   ? sidebar.style.selectedText
                                                   : (sidebar.style ? sidebar.style.onSurface : "#333333")
                                            elide: Text.ElideRight
                                        }

                                        Rectangle {
                                            anchors.left: parent.left
                                            anchors.right: parent.right
                                            anchors.bottom: parent.bottom
                                            anchors.leftMargin: 56
                                            anchors.rightMargin: 14
                                            height: 1
                                            visible: index < sidebar.pagesFor(group.key).length - 1
                                            color: sidebar.style ? sidebar.style.dividerColor : "#dddddd"
                                        }

                                        MouseArea {
                                            id: area
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            onClicked: sidebar.selected(modelData.index)
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            spacing: 8

            Rectangle {
                Layout.preferredWidth: 24
                Layout.preferredHeight: 24
                radius: 12
                color: style ? style.iconCircle : "#e8def8"

                DuxIcon {
                    anchors.centerIn: parent
                    name: "status"
                    size: 13
                    color: style ? style.primary : "#6750a4"
                }
            }

            Label {
                Layout.fillWidth: true
                text: companion.dmsTheme.name || "DMS"
                font.pixelSize: 12
                color: style ? style.onSurfaceVariant : "#777777"
                elide: Text.ElideRight
            }
        }
    }
}
