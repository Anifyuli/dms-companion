import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

ApplicationWindow {
    id: win

    visible: !smokeMode
    width: 1100
    height: 940
    minimumWidth: 500
    minimumHeight: 400
    flags: Qt.FramelessWindowHint
    title: tr.t("appTitle")
    color: win.style ? win.style.paneColor : "#1b191e"

    property var tr: Strings {}
    property QtObject style: DuxTheme { source: companion.dmsTheme }
    property int currentPage: 0
    property var pageKeys: ["overview", "actions", "splashTitle", "panelTitle", "shortcutsTitle", "bindsTitle", "loTitle", "status", "creditsTitle"]
    readonly property bool compactNav: win.width < 820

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
            readonly property real targetWidth: win.compactNav ? 72
                                                              : (win.style ? win.style.sidebarWidth : 336)
            Layout.preferredWidth: nav.targetWidth
            Layout.minimumWidth: nav.targetWidth
            Layout.maximumWidth: nav.targetWidth
            Layout.fillHeight: true
            compact: win.compactNav
            style: win.style
            tr: win.tr
            currentIndex: win.currentPage
            onSelected: win.currentPage = index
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
                            visible: headerArea.width > 420
                            id: languageCombo
                            style: win.style
                            model: ["Bahasa Indonesia", "English", "Español",
                                    "日本語", "中文"]
                            icons: ["qrc:/assets/flags/id.svg", "qrc:/assets/flags/gb.svg",
                                    "qrc:/assets/flags/es.svg", "qrc:/assets/flags/jp.svg",
                                    "qrc:/assets/flags/cn.svg"]
                            property var values: ["id", "en", "es", "ja", "zh"]
                            implicitWidth: 190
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
                        spacing: headerArea.inset
                        z: 1

                        DuxWindowButton {
                            style: win.style
                            glyphName: windowControls.maximized ? "restore" : "maximize"
                            Accessible.name: win.tr.t(windowControls.maximized ? "restore" : "maximize")
                            onClicked: windowControls.toggleMaximize()
                        }

                        DuxWindowButton {
                            style: win.style
                            glyphName: "close"
                            muted: true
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

                    CreditsPage {
                        style: win.style
                        tr: win.tr
                    }
                }
            }
        }
    }

    Connections {
        target: companion
        onCommandFinished: companion.refresh()
    }

    // Live values (e.g. Bluetooth power toggled from the desktop widget)
    // change outside this process, so poll while the window is visible.
    Timer {
        interval: 5000
        repeat: true
        running: win.visible && !smokeMode
        onTriggered: companion.refresh()
    }

    onVisibleChanged: {
        if (visible)
            companion.refresh()
    }

    onCurrentPageChanged: companion.refresh()

    Component.onCompleted: companion.refresh()
}
