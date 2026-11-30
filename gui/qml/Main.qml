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
    title: tr.t("appTitle")
    color: win.style ? win.style.paneColor : "#1b191e"

    property var tr: Strings {}
    property QtObject style: DuxTheme { source: companion.dmsTheme }
    property int currentPage: 0
    property var pageKeys: ["dashboard", "actions", "splashTitle", "panelTitle", "inputTitle", "loTitle"]

    Shortcut {
        sequence: companion.guiShortcuts.open || ""
        onActivated: {
            win.show()
            win.raise()
        }
    }

    Shortcut {
        sequence: companion.guiShortcuts.refresh || ""
        onActivated: companion.refresh()
    }

    Shortcut {
        sequence: companion.guiShortcuts.apply || ""
        onActivated: companion.run(["flatpak-icons", "apply"])
    }

    Shortcut {
        sequence: companion.guiShortcuts.bluetooth || ""
        onActivated: companion.run(["bluetooth", "toggle"])
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        NavSidebar {
            id: nav
            Layout.preferredWidth: win.style ? win.style.sidebarWidth : 336
            Layout.fillHeight: true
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
                    Layout.fillWidth: true
                    Layout.preferredHeight: win.style ? win.style.headerHeight : 72

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: win.style ? win.style.pagePaddingH : 40
                        anchors.rightMargin: win.style ? win.style.pagePaddingH : 40
                        spacing: win.style ? win.style.spacingM : 8

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: win.style ? win.style.spacingXS : 2

                            Label {
                                Layout.fillWidth: true
                                text: win.tr.t("appTitle") + "  ›  " +
                                      win.tr.t(win.pageKeys[win.currentPage])
                                font.family: win.style ? win.style.fontFamily : "Noto Sans"
                                font.pixelSize: 12
                                color: win.style ? win.style.onSurfaceVariant : "#cac4cf"
                                elide: Text.ElideRight
                            }

                            Label {
                                Layout.fillWidth: true
                                text: win.tr.t(win.pageKeys[win.currentPage])
                                font.family: win.style ? win.style.fontFamily : "Noto Sans"
                                font.pixelSize: 28
                                font.weight: Font.Medium
                                color: win.style ? win.style.onSurface : "#e6e0e9"
                                elide: Text.ElideRight
                            }
                        }

                        DuxButton {
                            style: win.style
                            variant: "text"
                            glyphName: "language"
                            text: win.tr.language === "id" ? "EN" : "ID"
                            onClicked: win.tr.language = win.tr.language === "id" ? "en" : "id"
                        }

                        DuxButton {
                            style: win.style
                            variant: "icon"
                            glyphName: "refresh"
                            enabled: !companion.busy
                            onClicked: companion.refresh()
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

                    InputsPage {
                        style: win.style
                        tr: win.tr
                    }

                    LibreOfficePage {
                        style: win.style
                        tr: win.tr
                    }
                }
            }
        }
    }

    Component.onCompleted: companion.refresh()
}
