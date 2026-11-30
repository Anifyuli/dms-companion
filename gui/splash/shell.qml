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
    property var prefs: ({
        theme: "dark",
        accent: "#8ab4f8",
        title: "DMS Companion",
        message: "Desktop starting…",
        duration: 1800,
        enabled: true
    })

    function applyPrefs(text) {
        const next = {
            theme: root.prefs.theme,
            accent: root.prefs.accent,
            title: root.prefs.title,
            message: root.prefs.message,
            duration: root.prefs.duration,
            enabled: root.prefs.enabled
        };
        const lines = String(text || "").split("\n");
        for (const line of lines) {
            const eq = line.indexOf("=");
            if (eq <= 0)
                continue;
            const key = line.slice(0, eq).trim();
            const value = line.slice(eq + 1).trim();
            if (key === "theme" && (value === "dark" || value === "light" || value === "system"))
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
            } else if (key === "enabled")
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
        color: root.prefs.theme === "light" ? "#f6f7f9" : "#10131a"
        exclusionMode: ExclusionMode.Ignore
        focusable: false

        WlrLayershell.layer: WlrLayer.Overlay
        WlrLayershell.namespace: "dms-companion-splash"

        Rectangle {
            width: Math.min(220, splash.width / 2)
            height: 4
            radius: 2
            color: root.prefs.accent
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

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: 8
            spacing: 10

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.prefs.title
                color: root.prefs.theme === "light" ? "#202124" : "#f2f3f5"
                font.pixelSize: 26
                font.bold: true
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.prefs.message
                color: root.prefs.theme === "light" ? "#444444" : "#b8bec9"
                font.pixelSize: 14
            }
        }
    }
}
