import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

ApplicationWindow {
    id: win

    visible: !smokeMode
    width: 1120
    height: 760
    minimumWidth: 900
    minimumHeight: 620
    title: tr.t("appTitle")

    property var tr: Strings {}
    property QtObject style: DuxTheme { source: companion.dmsTheme }
    property int currentPage: 0
    property bool logExpanded: false
    property var pageKeys: ["dashboard", "actions", "splashTitle", "panelTitle", "inputTitle", "loTitle"]

    function lastLogLine() {
        const lines = companion.log.split("\n")
        for (let i = lines.length - 1; i >= 0; --i) {
            if (lines[i].trim().length > 0) return lines[i]
        }
        return tr.t("log")
    }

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
            Layout.preferredWidth: win.style ? win.style.sidebarWidth : 320
            Layout.fillHeight: true
            style: win.style
            tr: win.tr
            currentIndex: win.currentPage
            onSelected: win.currentPage = index
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: win.style ? win.style.paneColor : "#211f24"

            ColumnLayout {
                anchors.fill: parent
                spacing: 0

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 72
                    color: win.style ? win.style.paneColor : "#211f24"

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: win.style ? win.style.panePadding : 24
                        anchors.rightMargin: win.style ? win.style.panePadding : 24
                        spacing: win.style ? win.style.spacingM : 12

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2

                            Label {
                                Layout.fillWidth: true
                                text: win.tr.t("appTitle") + "  ›  " +
                                      win.tr.t(win.pageKeys[win.currentPage])
                                font.pixelSize: 12
                                color: win.style ? win.style.onSurfaceVariant : "#999999"
                                elide: Text.ElideRight
                            }

                            Label {
                                Layout.fillWidth: true
                                text: win.tr.t(win.pageKeys[win.currentPage])
                                font.pixelSize: 28
                                font.weight: Font.Medium
                                color: win.style ? win.style.onSurface : "#ffffff"
                                elide: Text.ElideRight
                            }
                        }

                        DuxButton {
                            style: win.style
                            quiet: true
                            glyphName: "language"
                            text: win.tr.language === "id" ? "EN" : "ID"
                            onClicked: win.tr.language = win.tr.language === "id" ? "en" : "id"
                        }

                        DuxButton {
                            style: win.style
                            quiet: true
                            glyphName: "refresh"
                            text: win.tr.t("refresh")
                            enabled: !companion.busy
                            onClicked: companion.refresh()
                        }
                    }

                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        height: 1
                        color: win.style ? win.style.borderColor : "transparent"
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

                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: win.logExpanded ? 138 : 32
                    color: win.style ? win.style.sidebarColor : "#141218"

                    Rectangle {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        height: 1
                        color: win.style ? win.style.borderColor : "transparent"
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.leftMargin: win.style ? win.style.panePadding : 24
                        anchors.rightMargin: win.style ? win.style.panePadding : 24
                        spacing: 0

                        RowLayout {
                            Layout.preferredHeight: 32
                            Layout.fillWidth: true
                            spacing: 8

                            Rectangle {
                                Layout.preferredWidth: 7
                                Layout.preferredHeight: 7
                                radius: 4
                                color: companion.busy
                                       ? (win.style ? win.style.primary : "#6750a4")
                                       : (win.style ? win.style.alpha(win.style.onSurfaceVariant, 0.5) : "#888888")
                            }

                            Label {
                                Layout.fillWidth: true
                                text: win.lastLogLine()
                                font.pixelSize: 11
                                color: win.style ? win.style.onSurfaceVariant : "#999999"
                                elide: Text.ElideRight
                            }

                            DuxButton {
                                visible: win.logExpanded
                                style: win.style
                                quiet: true
                                glyphName: "clear"
                                enabled: companion.log.length > 0
                                onClicked: companion.clearLog()
                            }

                            DuxButton {
                                style: win.style
                                quiet: true
                                text: win.logExpanded ? "▾" : "▴"
                                onClicked: win.logExpanded = !win.logExpanded
                            }
                        }

                        TextArea {
                            visible: win.logExpanded
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            readOnly: true
                            wrapMode: TextEdit.WrapAnywhere
                            text: companion.log
                            font.family: "monospace"
                            font.pixelSize: 11
                            color: win.style ? win.style.onSurface : "#ffffff"
                            background: Rectangle { color: "transparent" }
                        }
                    }
                }
            }
        }
    }

    Component.onCompleted: companion.refresh()
}
