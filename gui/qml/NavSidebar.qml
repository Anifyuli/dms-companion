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
    // Supplies [{page, item}] searchable setting rows; Main.qml collects them
    // from the live page tree so titles stay in the active language.
    property var optionProvider: null
    property var searchResults: []
    signal selected(int index)
    signal optionActivated(var result)

    function refreshResults() {
        const needle = query.trim().toLowerCase()
        const out = []
        if (needle.length > 0) {
            // Pages whose title/hint matches stay reachable while searching.
            for (let i = 0; i < pages.length; ++i) {
                const page = pages[i]
                const title = tr.t(page.titleKey).toLowerCase()
                const hint = tr.t(page.hintKey).toLowerCase()
                if (title.indexOf(needle) >= 0 || hint.indexOf(needle) >= 0 ||
                    page.id.indexOf(needle) >= 0) {
                    out.push({ page: i, pageMatch: true })
                }
            }
            if (typeof optionProvider === "function") {
                const options = optionProvider()
                for (let i = 0; i < options.length; ++i) {
                    const option = options[i]
                    const title = String(option.item.title || "").toLowerCase()
                    if (title.indexOf(needle) >= 0) {
                        out.push({ page: option.page, item: option.item })
                    }
                }
            }
        }
        searchResults = out
    }

    onQueryChanged: refreshResults()

    function clearSearch() {
        searchField.text = ""
    }

    readonly property var pages: [
        { id: "overview", titleKey: "overview", hintKey: "hintOverview", glyph: "overview", group: "workspace", tone: "#5b8def" },
        { id: "actions", titleKey: "actions", hintKey: "hintActions", glyph: "actions", group: "workspace", tone: "#43a866" },
        { id: "splash", titleKey: "splashTitle", hintKey: "hintSplash", glyph: "splash", group: "appearance", tone: "#9a6dd0" },
        { id: "panel", titleKey: "panelTitle", hintKey: "hintPanel", glyph: "panel", group: "appearance", tone: "#3fa8a0" },
        { id: "shortcuts", titleKey: "shortcutsTitle", hintKey: "hintShortcuts", glyph: "inputs", group: "input", tone: "#d66ba0" },
        { id: "binds", titleKey: "bindsTitle", hintKey: "hintBinds", glyph: "binds", group: "input", tone: "#d9a83c" },
        { id: "libreoffice", titleKey: "loTitle", hintKey: "hintLibreOffice", glyph: "libreoffice", group: "integrations", tone: "#d9703f" },
        { id: "status", titleKey: "status", hintKey: "hintStatus", glyph: "status", group: "integrations", tone: "#8d9bb5" }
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
                group: page.group,
                tone: page.tone
            })
        }
        return result
    }

    Rectangle {
        anchors.fill: parent
        color: style ? style.sidebarColor : "#141218"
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
                placeholderHint: sidebar.tr.t("searchSettings")
                onTextChanged: sidebar.query = text
                Keys.onEscapePressed: function(event) {
                    searchField.text = ""
                    event.accepted = true
                }
            }

            Rectangle {
                id: dmsButton
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                width: 36
                height: 36
                radius: sidebar.style ? sidebar.style.radiusL : 16
                // Same surface as an inactive sidebar card; hover lifts it
                // like the page rows do.
                color: dmsHoverFull.containsMouse && sidebar.style
                       ? sidebar.style.controlColor
                       : (sidebar.style ? sidebar.style.cardSurface : "#1b191e")
                Accessible.role: Accessible.Button
                Accessible.name: sidebar.tr.t("dmsSettings")

                Image {
                    anchors.centerIn: parent
                    width: 30
                    height: 30
                    source: sidebar.style && sidebar.style.isLight
                            ? "qrc:/assets/dux-logo-light.svg"
                            : "qrc:/assets/dux-logo-dark.svg"
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    sourceSize.width: 64
                    sourceSize.height: 64
                }

                MouseArea {
                    id: dmsHoverFull
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: companion.openDmsSettings()
                }

                ToolTip.visible: dmsHoverFull.containsMouse
                ToolTip.text: sidebar.tr.t("dmsSettings")
                ToolTip.delay: 400
            }
        }

        Rectangle {
            visible: sidebar.compact
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 40
            Layout.preferredHeight: 40
            radius: sidebar.style ? sidebar.style.radiusL : 20
            color: dmsHover.containsMouse && sidebar.style
                   ? sidebar.style.controlColor
                   : (sidebar.style ? sidebar.style.cardSurface : "#1b191e")
            Accessible.role: Accessible.Button
            Accessible.name: sidebar.tr.t("dmsSettings")

            Image {
                anchors.centerIn: parent
                width: 28
                height: 28
                source: sidebar.style && sidebar.style.isLight
                        ? "qrc:/assets/dux-logo-light.svg"
                        : "qrc:/assets/dux-logo-dark.svg"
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
                    // While searching the page list is replaced by matching
                    // setting rows; picking one jumps straight to the option.
                    model: sidebar.query.trim().length > 0
                           ? sidebar.searchResults : sidebar.visiblePages()

                    Item {
                        // Option hits carry {page,item}; page hits {page,pageMatch}.
                        readonly property bool isResult: modelData.item !== undefined
                        readonly property bool isPageResult: modelData.pageMatch === true
                        readonly property var resultPage: (isResult || isPageResult)
                            ? sidebar.pages[modelData.page] : null
                        readonly property int entryIndex: isPageResult
                            ? modelData.page : modelData.index
                        readonly property string entryGroup: resultPage
                            ? resultPage.group : modelData.group
                        readonly property color entryTone:
                            (resultPage ? resultPage.tone : modelData.tone) || "transparent"
                        readonly property bool active: !isResult &&
                            sidebar.currentIndex === entryIndex
                        readonly property bool rowHovered: rowArea.containsMouse

                        Layout.fillWidth: true
                        Layout.preferredHeight: sidebar.style ? sidebar.style.sidebarRowHeight : 56
                        Accessible.role: Accessible.Button
                        Accessible.name: isResult ? modelData.item.title
                            : sidebar.tr.t(resultPage ? resultPage.titleKey
                                                      : modelData.titleKey)

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 4
                            radius: sidebar.style ? sidebar.style.radiusL : 16
                            // Every option is a small rounded card so the active
                            // page stays obvious against the host-colored rail.
                            color: active
                                   ? (sidebar.style ? sidebar.style.selectedPill : "#36343a")
                                   : rowHovered
                                      ? (sidebar.style ? sidebar.style.controlColor : "#2b292f")
                                      : (sidebar.style ? sidebar.style.cardSurface : "#1b191e")
                        }

                        Rectangle {
                            anchors.left: parent.left
                            anchors.leftMargin: sidebar.compact ? 10 : 16
                            anchors.verticalCenter: parent.verticalCenter
                            width: sidebar.style ? sidebar.style.iconCircleSize : 36
                            height: sidebar.style ? sidebar.style.iconCircleSize : 36
                            radius: width / 2
                            color: sidebar.style
                                   ? (active ? sidebar.style.alpha(sidebar.style.iconTone(entryTone, entryGroup), 0.28)
                                             : sidebar.style.alpha(sidebar.style.iconTone(entryTone, entryGroup), 0.14))
                                   : "#36343a"

                            DuxIcon {
                                anchors.centerIn: parent
                                name: resultPage ? resultPage.glyph : modelData.glyph
                                size: sidebar.style ? sidebar.style.iconSize : 20
                                color: sidebar.style ? sidebar.style.iconTone(entryTone, entryGroup) : "#e6e0e9"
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
                                text: isResult ? modelData.item.title
                                               : sidebar.tr.t(resultPage
                                                    ? resultPage.titleKey
                                                    : modelData.titleKey)
                                font.family: sidebar.style ? sidebar.style.fontFamily : ""
                                font.pixelSize: 14
                                font.weight: Font.Medium
                                color: sidebar.style ? sidebar.style.onSurface : "#e6e0e9"
                                elide: Text.ElideRight
                            }

                            Label {
                                Layout.fillWidth: true
                                text: isResult ? sidebar.tr.t(resultPage.titleKey)
                                               : sidebar.tr.t(resultPage
                                                    ? resultPage.hintKey
                                                    : modelData.hintKey)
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
                            onClicked: isResult ? sidebar.optionActivated(modelData)
                                                : sidebar.selected(entryIndex)
                        }

                        // Icon-only sidebar: say what each icon is.
                        ToolTip.visible: sidebar.compact && rowArea.containsMouse
                        ToolTip.text: isResult ? modelData.item.title
                            : sidebar.tr.t(resultPage ? resultPage.titleKey
                                                      : modelData.titleKey)
                        ToolTip.delay: 400
                    }
                }
            }
        }

        Label {
            visible: !sidebar.compact && sidebar.query.trim().length > 0 &&
                     sidebar.searchResults.length === 0
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: sidebar.tr.t("noSearchResults")
            font.family: sidebar.style ? sidebar.style.fontFamily : ""
            font.pixelSize: 12
            color: sidebar.style ? sidebar.style.onSurfaceVariant : "#cac4cf"
            wrapMode: Text.Wrap
        }
    }
}
