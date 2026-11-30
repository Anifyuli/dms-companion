pragma ComponentBehavior: Bound

import QtQuick
import Quickshell
import Quickshell.Io
import Quickshell.Wayland

// Rendered by Quickshell only. The Qt/QML GUI process never draws this splash.
ShellRoot {
    id: root

    property string configRoot: {
        const xdg = Quickshell.env("XDG_CONFIG_HOME");
        const home = Quickshell.env("HOME");
        return xdg ? xdg : (home ? home + "/.config" : "");
    }
    // Preview overrides this path; saved startup config stays untouched.
    property string configOverride: Quickshell.env("DMS_COMPANION_SPLASH_CONFIG") || ""
    property string configPath: configOverride || configRoot + "/dms-companion-gui/prefs.conf"
    property bool started: false
    property real progress: 0
    property var prefs: ({
        theme: "dark",
        accent: "#8ab4f8",
        title: "DMS Companion",
        message: "Desktop starting…",
        duration: 1800,
        layout: "center",
        enabled: true
    })

    function luminance(hex) {
        const r = parseInt(hex.substr(1, 2), 16) / 255;
        const g = parseInt(hex.substr(3, 2), 16) / 255;
        const b = parseInt(hex.substr(5, 2), 16) / 255;
        return 0.2126 * r + 0.7152 * g + 0.0722 * b;
    }

    // Three built-in themes: "dark" (Midnight), "light" (Paper) and "accent"
    // (the whole splash takes the accent colour with auto-contrast text).
    // "system" resolves through the desktop colour scheme. Every value can
    // still be overridden per-key from prefs.conf.
    function palette() {
        let theme = root.prefs.theme;
        if (theme === "system") {
            theme = Qt.styleHints.colorScheme === Qt.Light ? "light" : "dark";
        }
        const accent = root.prefs.accent || "#8ab4f8";
        if (theme === "accent") {
            const light = luminance(accent) > 0.55;
            return {
                bg: accent,
                bar: light ? "#10131a" : "#f6f7f9",
                text: light ? "#10131a" : "#f6f7f9",
                message: light ? "#2b2f36" : "#d7dce4"
            };
        }
        if (theme === "light") {
            return { bg: "#f6f7f9", bar: accent, text: "#202124", message: "#444444" };
        }
        return { bg: "#10131a", bar: accent, text: "#f2f3f5", message: "#b8bec9" };
    }

    readonly property var pal: root.palette()

    function applyPrefs(text) {
        const next = {
            theme: root.prefs.theme,
            accent: root.prefs.accent,
            title: root.prefs.title,
            message: root.prefs.message,
            duration: root.prefs.duration,
            layout: root.prefs.layout,
            enabled: root.prefs.enabled
        };
        const lines = String(text || "").split("\n");
        for (const line of lines) {
            const eq = line.indexOf("=");
            if (eq <= 0)
                continue;
            const key = line.slice(0, eq).trim();
            const value = line.slice(eq + 1).trim();
            if (key === "theme" && (value === "dark" || value === "light" ||
                                    value === "system" || value === "accent"))
                next.theme = value;
            else if (key === "accent" && /^#[0-9a-fA-F]{6}$/.test(value))
                next.accent = value;
            else if (key === "title" && value.length > 0 && value.length <= 120)
                next.title = value;
            else if (key === "message" && value.length <= 120)
                next.message = value;
            else if (key === "duration") {
                const duration = Number(value);
                if (duration >= 200 && duration <= 15000)
                    next.duration = duration;
            } else if (key === "layout" &&
                       (value === "center" || value === "minimal" || value === "bottom"))
                next.layout = value;
            else if (key === "enabled")
                next.enabled = value === "true";
        }
        root.prefs = next;
        if (root.started && !root.prefs.enabled)
            Qt.quit();
    }

    FileView {
        id: prefsFile
        path: root.configPath
        blockLoading: true
        onLoaded: root.applyPrefs(text())
        onFileChanged: {
            reload();
            root.applyPrefs(text());
        }
    }

    NumberAnimation on progress {
        from: 0
        to: 1
        duration: root.prefs.duration
        easing.type: Easing.InOutQuad
        running: root.started && root.prefs.enabled
    }

    Timer {
        id: exitTimer
        interval: root.prefs.duration
        repeat: false
        running: root.started && root.prefs.enabled
        onTriggered: Qt.quit()
    }

    Component.onCompleted: {
        root.started = true;
        if (!root.prefs.enabled)
            Qt.quit();
    }

    PanelWindow {
        id: splash
        visible: root.prefs.enabled
        anchors {
            left: true
            right: true
            top: true
            bottom: true
        }
        color: root.pal.bg
        exclusionMode: ExclusionMode.Ignore
        focusable: false

        WlrLayershell.layer: WlrLayer.Overlay
        WlrLayershell.namespace: "dms-companion-splash"

        // Layout "center": floating progress bar above the text block.
        Rectangle {
            visible: root.prefs.layout === "center"
            width: Math.min(220, splash.width / 2)
            height: 4
            radius: 2
            color: root.pal.bar
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: -46

            PropertyAnimation on width {
                from: 0
                to: Math.min(220, splash.width / 2)
                duration: root.prefs.duration
                easing.type: Easing.InOutQuad
            }
        }

        // Layout "bottom": full-width progress line pinned to the bottom edge.
        Rectangle {
            visible: root.prefs.layout === "bottom"
            width: splash.width
            height: 3
            color: root.pal.bar
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom

            Rectangle {
                height: parent.height
                width: parent.width * root.progress
                color: root.pal.bar
            }
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: root.prefs.layout === "bottom" ? -24 : 8
            spacing: root.prefs.layout === "minimal" ? 6 : 10

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.prefs.title
                color: root.pal.text
                font.pixelSize: root.prefs.layout === "minimal" ? 20 : 26
                font.bold: true
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.prefs.message
                color: root.pal.message
                font.pixelSize: 14
                visible: root.prefs.layout !== "minimal" || root.prefs.message !== ""
            }
        }
    }
}
