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
        { id: "overview", titleKey: "dashboard", hintKey: "hintOverview", glyph: "overview", group: "workspace" },
        { id: "actions", titleKey: "actions", hintKey: "hintActions", glyph: "actions", group: "workspace" },
        { id: "splash", titleKey: "splashTitle", hintKey: "hintSplash", glyph: "splash", group: "appearance" },
        { id: "panel", titleKey: "panelTitle", hintKey: "hintPanel", glyph: "panel", group: "appearance" },
        { id: "inputs", titleKey: "inputTitle", hintKey: "hintInputs", glyph: "inputs", group: "input" },
        { id: "libreoffice", titleKey: "loTitle", hintKey: "hintLibreOffice", glyph: "libreoffice", group: "integrations" }
    ]

    function visiblePages() {
        const needle = query.trim().toLowerCase()
        const result = []
        for (let i = 0; i < pages.length; ++i) {
            const page = pages[i]
            const title = tr.t(page.titleKey).toLowerCase()
            const hint = tr.t(page.hintKey).toLowerCase()
            if (needle.length > 0 && title.indexOf(needle) < 0 &&
                hint.indexOf(needle) < 0 && page.id.indexOf(needle) < 0) {
                continue
            }
            result.push({
                index: i,
                titleKey: page.titleKey,
                hintKey: page.hintKey,
                glyph: page.glyph,
                group: page.group
            })
        }
        return result
    }

    function startsGroup(rowIndex) {
        const rows = visiblePages()
        return rowIndex === 0 || rows[rowIndex - 1].group !== rows[rowIndex].group
    }

    function nextInGroup(rowIndex) {
        const rows = visiblePages()
        return rowIndex + 1 < rows.length && rows[rowIndex + 1].group === rows[rowIndex].group
    }

    Rectangle {
        anchors.fill: parent
        color: style ? style.sidebarColor : "#141218"
    }

    Rectangle {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        width: 1
        color: style ? style.dividerColor : "transparent"
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: style ? style.paneMargin : 12
        spacing: style ? style.spacingXL : 16

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: style ? style.searchHeight : 48

            DuxField {
                id: searchField
                anchors.fill: parent
                style: sidebar.style
                glyphName: "search"
                trailingInset: 48
                placeholderText: sidebar.tr.t("searchPages")
                onTextChanged: sidebar.query = text
            }

            Rectangle {
                anchors.right: parent.right
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                width: 32
                height: 32
                radius: 16
                color: sidebar.style ? sidebar.style.groupCircle("appearance") : "#36343a"

                Image {
                    anchors.centerIn: parent
                    width: 22
                    height: 22
                    source: "qrc:/assets/dms-companion-gui.png"
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }
            }
        }

        Flickable {
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: rowsColumn.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            ColumnLayout {
                id: rowsColumn
                width: parent.width
                spacing: 0

                Repeater {
                    model: sidebar.visiblePages()

                    Item {
                        readonly property bool active: sidebar.currentIndex === modelData.index
                        readonly property bool rowHovered: rowArea.containsMouse
                        property int rowIndex: index

                        Layout.fillWidth: true
                        Layout.preferredHeight: sidebar.style ? sidebar.style.sidebarRowHeight : 56
                        Layout.topMargin: rowIndex > 0 && sidebar.startsGroup(rowIndex)
                                          ? (sidebar.style ? sidebar.style.spacingXL : 16)
                                          : 0
                        Accessible.role: Accessible.Button
                        Accessible.name: sidebar.tr.t(modelData.titleKey)

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 4
                            radius: sidebar.style ? sidebar.style.radiusL : 16
                            color: active
                                   ? (sidebar.style ? sidebar.style.selectedContainer : "#36343a")
                                   : rowHovered
                                      ? (sidebar.style ? sidebar.style.hoverColor : "#2b292f")
                                      : "transparent"
                        }

                        Rectangle {
                            anchors.left: parent.left
                            anchors.leftMargin: 16
                            anchors.verticalCenter: parent.verticalCenter
                            width: sidebar.style ? sidebar.style.iconCircleSize : 36
                            height: sidebar.style ? sidebar.style.iconCircleSize : 36
                            radius: width / 2
                            color: sidebar.style
                                   ? (active ? sidebar.style.groupCircle(modelData.group)
                                             : sidebar.style.alpha(sidebar.style.onSurface, 0.06))
                                   : "#36343a"

                            DuxIcon {
                                anchors.centerIn: parent
                                name: modelData.glyph
                                size: sidebar.style ? sidebar.style.iconSize : 20
                                color: active && sidebar.style
                                       ? sidebar.style.groupAccent(modelData.group)
                                       : (sidebar.style ? sidebar.style.onSurfaceVariant : "#cac4cf")
                            }
                        }

                        ColumnLayout {
                            anchors.left: parent.left
                            anchors.leftMargin: 64
                            anchors.right: parent.right
                            anchors.rightMargin: 16
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: sidebar.style ? sidebar.style.spacingXS : 2

                            Label {
                                Layout.fillWidth: true
                                text: sidebar.tr.t(modelData.titleKey)
                                font.family: sidebar.style ? sidebar.style.fontFamily : "Noto Sans"
                                font.pixelSize: 14
                                font.weight: Font.Medium
                                color: sidebar.style ? sidebar.style.onSurface : "#e6e0e9"
                                elide: Text.ElideRight
                            }

                            Label {
                                Layout.fillWidth: true
                                text: sidebar.tr.t(modelData.hintKey)
                                font.family: sidebar.style ? sidebar.style.fontFamily : "Noto Sans"
                                font.pixelSize: 12
                                color: sidebar.style ? sidebar.style.onSurfaceVariant : "#cac4cf"
                                elide: Text.ElideRight
                            }
                        }

                        Rectangle {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.leftMargin: 16
                            anchors.rightMargin: 16
                            height: 1
                            visible: sidebar.nextInGroup(rowIndex)
                            color: sidebar.style ? sidebar.style.dividerColor : "#49454f"
                        }

                        MouseArea {
                            id: rowArea
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: sidebar.selected(modelData.index)
                        }
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            spacing: sidebar.style ? sidebar.style.spacingM : 8

            Rectangle {
                Layout.preferredWidth: 24
                Layout.preferredHeight: 24
                radius: 12
                color: sidebar.style ? sidebar.style.groupCircle("workspace") : "#36343a"

                DuxIcon {
                    anchors.centerIn: parent
                    name: "status"
                    size: 16
                    color: sidebar.style ? sidebar.style.primary : "#d0bcff"
                }
            }

            Label {
                Layout.fillWidth: true
                text: companion.dmsTheme.name || "DMS"
                font.family: sidebar.style ? sidebar.style.fontFamily : "Noto Sans"
                font.pixelSize: 12
                color: sidebar.style ? sidebar.style.onSurfaceVariant : "#cac4cf"
                elide: Text.ElideRight
            }
        }
    }
}
