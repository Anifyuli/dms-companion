import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: win

    readonly property bool smokeActive: typeof smokeMode !== "undefined" ? smokeMode : false
    visible: !smokeActive
    readonly property var primaryGeometry:
        (Qt.application.screens.length > 0 &&
         Qt.application.screens[0].availableGeometry)
            ? Qt.application.screens[0].availableGeometry : null
    // The default 1100x940 does not fit small laptop panels (e.g. 1366x768);
    // clamp to the available screen geometry so nothing is cut off.
    width: Math.min(1100, primaryGeometry
                         ? primaryGeometry.width - 16 : 1100)
    height: Math.min(940, primaryGeometry
                          ? primaryGeometry.height - 16 : 940)
    minimumWidth: 480
    minimumHeight: 360
    flags: Qt.FramelessWindowHint
    title: tr.t("appTitle")
    color: win.style ? win.style.paneColor : "#1b191e"

    property var tr: Strings {}
    property QtObject style: DuxTheme { source: companion.dmsTheme }
    property int currentPage: 0
    property var searchOptions: []
    property var pageKeys: ["overview", "actions", "splashTitle", "panelTitle", "shortcutsTitle", "bindsTitle", "loTitle", "status"]
    // Icon-only sidebar below 900px: the 336px text sidebar left under 500px
    // for the page at 820px.
    readonly property bool compactNav: win.width < 900

    DuxWindowControls {
        id: windowControls
        targetWindow: win
        z: 20
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        NavSidebar {
            id: nav
            // Scales with the window between 264 and the Dux width (336).
            readonly property real targetWidth: win.compactNav ? 72
                : Math.max(264, Math.min(win.style ? win.style.sidebarWidth : 336,
                                         win.width * 0.3))
            Layout.preferredWidth: nav.targetWidth
            Layout.minimumWidth: nav.targetWidth
            Layout.maximumWidth: nav.targetWidth
            Layout.fillHeight: true
            compact: win.compactNav
            style: win.style
            tr: win.tr
            currentIndex: win.currentPage
            optionProvider: function() { return win.searchOptions }
            onSelected: function(index) { win.currentPage = index }
            onOptionActivated: function(result) {
                win.revealSearchOption(result)
                nav.clearSearch()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: win.style ? win.style.paneColor : "#1b191e"

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                Item {
                    id: headerArea

                    Layout.fillWidth: true
                    Layout.preferredHeight: win.style ? win.style.headerHeight : 64

                    readonly property real inset: win.style ? win.style.windowInset : 12
                    readonly property real reserve: windowButtons.width + headerActions.width + inset * 2

                    MouseArea {
                        anchors.fill: parent
                        anchors.rightMargin: headerArea.reserve
                        z: 0
                        onPressed: windowControls.startMove()
                        onDoubleClicked: windowControls.toggleMaximize()
                    }

                    Item {
                        id: headerTitle
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.leftMargin: win.style ? win.style.pagePaddingH : 40
                        anchors.right: parent.right
                        anchors.rightMargin: headerArea.reserve
                        z: 1

                        Label {
                            anchors.centerIn: parent
                            width: parent.width
                            text: win.tr.t("appTitle")
                            font.family: win.style ? win.style.fontFamily : ""
                            font.pixelSize: win.style ? win.style.headerFontSize : 16
                            font.weight: Font.Medium
                            color: win.style ? win.style.onSurface : "#e6e0e9"
                            horizontalAlignment: win.width > 860
                                               ? Text.AlignHCenter : Text.AlignLeft
                            elide: Text.ElideRight
                        }
                    }

                    Row {
                        id: headerActions
                        anchors.right: windowButtons.left
                        anchors.rightMargin: headerArea.inset
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: headerArea.inset
                        z: 1

                        DuxCombo {
                            visible: headerArea.width > 380
                            id: languageCombo
                            style: win.style
                            // Only the language code when the header is tight.
                            compactDisplay: headerArea.width < 560
                            popupMinWidth: 240
                            model: ["ID  Indonesia", "EN  English",
                                    "ES  Español", "JP  日本語", "CN  中文"]
                            property var values: ["id", "en", "es", "ja", "zh"]
                            implicitWidth: languageCombo.compactDisplay ? 96 : 190
                            currentIndex: Math.max(0, languageCombo.values.indexOf(win.tr.language))
                            onActivated: function(index) {
                                win.tr.language = languageCombo.values[index]
                            }
                        }
                    }

                    Row {
                        id: windowButtons
                        anchors.right: parent.right
                        anchors.rightMargin: headerArea.inset
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 0
                        z: 1

                        DuxWindowButton {
                            style: win.style
                            glyphName: windowControls.maximized ? "fullscreen_exit" : "fullscreen"
                            Accessible.name: win.tr.t(windowControls.maximized ? "restore" : "maximize")
                            onClicked: windowControls.toggleMaximize()
                        }

                        DuxWindowButton {
                            style: win.style
                            glyphName: "close"
                            Accessible.name: win.tr.t("closeWindow")
                            onClicked: win.close()
                        }
                    }
                }

                StackLayout {
                    id: stack
                    objectName: "stack"
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: win.currentPage

                    OverviewPage {
                        style: win.style
                        tr: win.tr
                        onPageRequested: win.currentPage = index
                    }

                    ActionsPage {
                        style: win.style
                        tr: win.tr
                    }

                    SplashPage {
                        style: win.style
                        tr: win.tr
                    }

                    PanelPage {
                        style: win.style
                        tr: win.tr
                    }

                    ShortcutsPage {
                        style: win.style
                        tr: win.tr
                    }

                    InputsPage {
                        style: win.style
                        tr: win.tr
                    }

                    LibreOfficePage {
                        style: win.style
                        tr: win.tr
                    }

                    StatusPage {
                        style: win.style
                        tr: win.tr
                    }

                }
            }
        }
    }

    property string toastText: ""
    property bool toastOk: true
    property bool toastVisible: false

    function showToast(ok, text) {
        toastOk = ok
        toastText = text
        toastVisible = true
        toastTimer.restart()
    }

    Timer {
        id: toastTimer
        interval: 2600
        onTriggered: win.toastVisible = false
    }

    Rectangle {
        visible: win.toastVisible
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 28
        width: toastRow.implicitWidth + 36
        height: 42
        radius: 21
        color: win.style ? win.style.controlNestedColor : "#2b292f"
        border.color: win.style ? win.style.alpha(win.style.outline, 0.6) : "#49454f"
        border.width: 1
        z: 100

        Behavior on opacity {
            NumberAnimation { duration: 160 }
        }
        opacity: visible ? 1.0 : 0.0

        Row {
            id: toastRow
            anchors.centerIn: parent
            spacing: 10

            DuxIcon {
                width: 16
                height: 16
                anchors.verticalCenter: parent.verticalCenter
                style: win.style
                name: win.toastOk ? "check" : "close"
                color: win.toastOk
                       ? (win.style ? win.style.primary : "#8ab4f8")
                       : (win.style ? win.style.onSurfaceVariant : "#cac4cf")
                size: 16
            }

            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: win.toastText
                font.family: win.style ? win.style.fontFamily : ""
                font.pixelSize: 13
                color: win.style ? win.style.onSurface : "#e6e0e9"
                elide: Text.ElideRight
                width: Math.min(implicitWidth, Math.min(460, win.width - 140))
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                win.toastVisible = false
                var statusIndex = win.pageKeys.indexOf("status")
                if (statusIndex >= 0)
                    win.currentPage = statusIndex
            }
        }
    }

    Connections {
        target: companion
        function onCommandStarted(label) {
            win.showToast(true, win.tr.t("applying") + " — " + label)
        }
        function onCommandFinished(label, success, output) {
            companion.refresh()
            var prefix = success ? win.tr.t("done") : win.tr.t("failed")
            win.showToast(success, prefix + " — " + label)
        }
        function onValidationDone(ok) {
            var prefix = ok ? win.tr.t("done") : win.tr.t("failed")
            win.showToast(ok, prefix + " — " + win.tr.t("shortcutsTitle"))
        }
        function onSaveDone(label, ok) {
            var prefix = ok ? win.tr.t("done") : win.tr.t("failed")
            win.showToast(ok, prefix + " — " + label)
        }
    }

    // Live values (e.g. Bluetooth power toggled from the desktop widget)
    // change outside this process, so poll while the window is visible.
    Timer {
        interval: 5000
        repeat: true
        running: win.visible && !win.smokeActive
        onTriggered: companion.refresh()
    }

    onVisibleChanged: {
        if (visible)
            companion.refresh()
    }

    onCurrentPageChanged: companion.refresh()

    function findDescendant(item, predicate) {
        if (!item)
            return null
        if (predicate(item))
            return item
        const kids = item.childItems || []
        for (let i = 0; i < kids.length; ++i) {
            const found = findDescendant(kids[i], predicate)
            if (found)
                return found
        }
        return null
    }

    // Every SettingRow exposes `title` + `searchFlash`; walking the live page
    // tree keeps the index in sync with the active language automatically.
    function collectSearchOptions() {
        const out = []
        const walk = function(item, page) {
            if (!item)
                return
            if (typeof item.title === "string" && item.title.length > 0 &&
                item.searchFlash !== undefined) {
                out.push({ page: page, item: item })
            }
            const kids = item.childItems || []
            for (let i = 0; i < kids.length; ++i)
                walk(kids[i], page)
        }
        const pages = stack.children
        for (let p = 0; p < pages.length; ++p)
            walk(pages[p], p)
        return out
    }

    function revealSearchOption(option) {
        if (!option || !option.item)
            return
        win.currentPage = option.page
        const pageItem = stack.children[option.page]
        const flick = findDescendant(pageItem,
            function(item) { return item.objectName === "settingsFlick" })
        if (!flick)
            return
        const pos = option.item.mapToItem(flick.contentItem, 0, 0)
        const maxY = Math.max(0, flick.contentHeight - flick.height)
        flick.contentY = Math.max(0, Math.min(maxY, pos.y - 32))
        option.item.searchFlash = true
    }

    Component.onCompleted: {
        companion.refresh()
        win.searchOptions = collectSearchOptions()
    }

    Binding {
        target: companion
        property: "language"
        value: win.tr.language
    }
}
