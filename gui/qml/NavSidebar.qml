import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: sidebar

    property var style
    property var tr
    property int currentIndex: 0
    property string query: ""
    property bool compact: false
    signal selected(int index)

    readonly property var pages: [
        { id: "overview", titleKey: "overview", hintKey: "hintOverview", glyph: "overview", group: "workspace" },
        { id: "actions", titleKey: "actions", hintKey: "hintActions", glyph: "actions", group: "workspace" },
        { id: "splash", titleKey: "splashTitle", hintKey: "hintSplash", glyph: "splash", group: "appearance" },
        { id: "panel", titleKey: "panelTitle", hintKey: "hintPanel", glyph: "panel", group: "appearance" },
        { id: "shortcuts", titleKey: "shortcutsTitle", hintKey: "hintShortcuts", glyph: "inputs", group: "input" },
        { id: "binds", titleKey: "bindsTitle", hintKey: "hintBinds", glyph: "binds", group: "input" },
        { id: "libreoffice", titleKey: "loTitle", hintKey: "hintLibreOffice", glyph: "libreoffice", group: "integrations" },
        { id: "status", titleKey: "status", hintKey: "hintStatus", glyph: "status", group: "integrations" }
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
        anchors.margins: sidebar.compact ? 8 : (style ? style.paneMargin : 12)
        spacing: sidebar.compact ? (style ? style.spacingM : 8) : (style ? style.spacingXL : 16)

        Item {
            visible: !sidebar.compact
            Layout.fillWidth: true
            Layout.preferredHeight: style ? style.searchHeight : 48

            DuxField {
                id: searchField
                anchors.fill: parent
                style: sidebar.style
                glyphName: "search"
                trailingInset: 56
                placeholderText: sidebar.tr.t("searchPages")
                onTextChanged: sidebar.query = text
            }

            Rectangle {
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                width: 36
                height: 36
                radius: 18
                color: "transparent"
                border.width: 1
                border.color: sidebar.style
                               ? sidebar.style.alpha(sidebar.style.onSurface, 0.28)
                               : "#5a5560"
                Accessible.role: Accessible.Button
                Accessible.name: sidebar.tr.t("dmsSettings")

                Image {
                    anchors.centerIn: parent
                    width: 30
                    height: 30
                    source: "qrc:/assets/dux.svg"
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    sourceSize.width: 64
                    sourceSize.height: 64
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: companion.openDmsSettings()
                }
            }
        }

        Rectangle {
            visible: sidebar.compact
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 40
            Layout.preferredHeight: 40
            radius: 20
            color: dmsHover.containsMouse && sidebar.style
                   ? sidebar.style.controlColor : "transparent"
            border.width: 1
            border.color: sidebar.style
                          ? sidebar.style.alpha(sidebar.style.onSurface, 0.28)
                          : "#5a5560"
            Accessible.role: Accessible.Button
            Accessible.name: sidebar.tr.t("dmsSettings")

            Image {
                anchors.centerIn: parent
                width: 28
                height: 28
                source: "qrc:/assets/dux.svg"
                fillMode: Image.PreserveAspectFit
                smooth: true
                sourceSize.width: 64
                sourceSize.height: 64
            }

            MouseArea {
                id: dmsHover
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: companion.openDmsSettings()
            }

            ToolTip.visible: dmsHover.containsMouse
            ToolTip.text: sidebar.tr.t("dmsSettings")
            ToolTip.delay: 400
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

                        Layout.fillWidth: true
                        Layout.preferredHeight: sidebar.style ? sidebar.style.sidebarRowHeight : 56
                        Accessible.role: Accessible.Button
                        Accessible.name: sidebar.tr.t(modelData.titleKey)

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 4
                            radius: sidebar.style ? sidebar.style.radiusL : 16
                            color: active
                                   ? (sidebar.style ? sidebar.style.selectedPill : "#36343a")
                                   : rowHovered
                                      ? (sidebar.style ? sidebar.style.controlColor : "#2b292f")
                                      : "transparent"
                        }

                        Rectangle {
                            anchors.left: parent.left
                            anchors.leftMargin: sidebar.compact ? 10 : 16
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
                                color: sidebar.style ? sidebar.style.onSurface : "#e6e0e9"
                            }
                        }

                        ColumnLayout {
                            visible: !sidebar.compact
                            anchors.left: parent.left
                            anchors.leftMargin: 64
                            anchors.right: parent.right
                            anchors.rightMargin: 16
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: sidebar.style ? sidebar.style.spacingXS : 2

                            Label {
                                Layout.fillWidth: true
                                text: sidebar.tr.t(modelData.titleKey)
                                font.family: sidebar.style ? sidebar.style.fontFamily : ""
                                font.pixelSize: 14
                                font.weight: Font.Medium
                                color: sidebar.style ? sidebar.style.onSurface : "#e6e0e9"
                                elide: Text.ElideRight
                            }

                            Label {
                                Layout.fillWidth: true
                                text: sidebar.tr.t(modelData.hintKey)
                                font.family: sidebar.style ? sidebar.style.fontFamily : ""
                                font.pixelSize: 12
                                color: sidebar.style ? sidebar.style.onSurfaceVariant : "#cac4cf"
                                elide: Text.ElideRight
                            }
                        }

                        MouseArea {
                            id: rowArea
                            anchors.fill: parent
                            hoverEnabled: true
                            onClicked: sidebar.selected(modelData.index)
                        }

                        // Icon-only sidebar: say what each icon is.
                        ToolTip.visible: sidebar.compact && rowArea.containsMouse
                        ToolTip.text: sidebar.tr.t(modelData.titleKey)
                        ToolTip.delay: 400
                    }
                }
            }
        }
    }
}
