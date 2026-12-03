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
    property real angle: 0
    property string dmsVersion: ""
    property var prefs: ({
        theme: "dark",
        accent: "#8ab4f8",
        title: "DMS Companion",
        message: "Desktop starting…",
        duration: 1800,
        layout: "center",
        logo: "",
        font: "",
        bgColor: "",
        textColor: "",
        indicator: "bar",
        logoSize: 0,
        duxLogoSize: 0,
        indicatorColor: "",
        spinnerStyle: "arc",
        showVersion: "false",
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
        let p;
        if (theme === "accent") {
            const light = luminance(accent) > 0.55;
            p = {
                bg: accent,
                bar: light ? "#10131a" : "#f6f7f9",
                text: light ? "#10131a" : "#f6f7f9",
                message: light ? "#2b2f36" : "#d7dce4",
                track: light ? "rgba(16,19,26,0.25)" : "rgba(246,247,249,0.25)"
            };
        } else if (theme === "light") {
            p = { bg: "#f6f7f9", bar: accent, text: "#202124", message: "#444444",
                  track: "rgba(0,0,0,0.15)" };
        } else {
            p = { bg: "#10131a", bar: accent, text: "#f2f3f5", message: "#b8bec9",
                  track: "rgba(255,255,255,0.25)" };
        }
        // Optional per-key colour overrides beat the theme palette.
        if (/^#[0-9a-fA-F]{6}$/.test(root.prefs.bgColor || ""))
            p.bg = root.prefs.bgColor;
        if (/^#[0-9a-fA-F]{6}$/.test(root.prefs.textColor || "")) {
            p.text = root.prefs.textColor;
            p.message = root.prefs.textColor;
        }
        return p;
    }

    function logoSource() {
        const l = root.prefs.logo || "";
        if (l === "")
            return "";
        if (/^(file|https?):\/\//.test(l))
            return l;
        if (l.charAt(0) === "/")
            return "file://" + l;
        return "";
    }

    function fontFamily() {
        return root.prefs.font || "";
    }

    function logoPx() {
        return root.prefs.logoSize > 0 ? root.prefs.logoSize
                                      : (root.prefs.layout === "brand" ? 96 : 64);
    }

    function duxLogoPx() {
        return root.prefs.duxLogoSize > 0 ? root.prefs.duxLogoSize : 40;
    }

    function showVersionText() {
        return root.prefs.showVersion === true || root.prefs.showVersion === "true";
    }

    function indicatorColor() {
        const c = root.prefs.indicatorColor || "";
        return /^#[0-9a-fA-F]{6}$/.test(c) ? c : root.pal.bar;
    }

    function paintSpinner(ctx, size) {
        ctx.reset();
        const cx = size / 2;
        const cy = size / 2;
        const radius = cx - 5;
        const style = root.prefs.spinnerStyle || "arc";
        ctx.lineWidth = 4;
        ctx.lineCap = "round";
        if (style === "dots") {
            ctx.fillStyle = root.pal.track;
            for (let i = 0; i < 12; ++i) {
                const a = i * Math.PI / 6 - Math.PI / 2;
                ctx.beginPath();
                ctx.arc(cx + Math.cos(a) * radius, cy + Math.sin(a) * radius, 2.2, 0, Math.PI * 2);
                ctx.fill();
            }
            ctx.fillStyle = root.indicatorColor();
            const head = Math.floor(root.angle / 30) % 12;
            for (let k = 0; k < 4; ++k) {
                const i = (head + k) % 12;
                const a = i * Math.PI / 6 - Math.PI / 2;
                ctx.globalAlpha = 1 - k * 0.28;
                ctx.beginPath();
                ctx.arc(cx + Math.cos(a) * radius, cy + Math.sin(a) * radius, 2.6, 0, Math.PI * 2);
                ctx.fill();
            }
            ctx.globalAlpha = 1;
            return;
        }
        if (style === "pulse") {
            const pulse = (Math.sin(root.angle * Math.PI / 180) + 1) / 2;
            ctx.globalAlpha = 0.35 + 0.5 * pulse;
            ctx.strokeStyle = root.indicatorColor();
            ctx.beginPath();
            ctx.arc(cx, cy, radius - 2 - 2 * pulse, 0, Math.PI * 2);
            ctx.stroke();
            ctx.globalAlpha = 0.18;
            ctx.beginPath();
            ctx.arc(cx, cy, radius, 0, Math.PI * 2);
            ctx.stroke();
            ctx.globalAlpha = 1;
            return;
        }
        ctx.strokeStyle = root.pal.track;
        ctx.beginPath();
        ctx.arc(cx, cy, radius, 0, Math.PI * 2);
        ctx.stroke();
        ctx.strokeStyle = root.indicatorColor();
        ctx.beginPath();
        ctx.arc(cx, cy, radius, root.angle * Math.PI / 180,
            (root.angle + 235) * Math.PI / 180);
        ctx.stroke();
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
            logo: root.prefs.logo,
            font: root.prefs.font,
            bgColor: root.prefs.bgColor,
            textColor: root.prefs.textColor,
            indicator: root.prefs.indicator,
            logoSize: root.prefs.logoSize,
            duxLogoSize: root.prefs.duxLogoSize,
            indicatorColor: root.prefs.indicatorColor,
            spinnerStyle: root.prefs.spinnerStyle,
            showVersion: root.prefs.showVersion,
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
                       (value === "center" || value === "minimal" ||
                        value === "bottom" || value === "brand"))
                next.layout = value;
            else if (key === "logo" && value.length <= 300)
                next.logo = value;
            else if (key === "font" && value.length <= 64)
                next.font = value;
            else if ((key === "bgColor" || key === "textColor") &&
                     (value === "" || /^#[0-9a-fA-F]{6}$/.test(value)))
                next[key] = value;
            else if (key === "indicator" &&
                     (value === "bar" || value === "spinner" || value === "none"))
                next.indicator = value;
            else if (key === "indicatorColor" &&
                     /^#[0-9a-fA-F]{6}$/.test(value))
                next.indicatorColor = value;
            else if (key === "spinnerStyle" &&
                     (value === "arc" || value === "dots" || value === "pulse"))
                next.spinnerStyle = value;
            else if (key === "logoSize") {
                const size = Number(value);
                if (size === 0 || (size >= 32 && size <= 256))
                    next.logoSize = size;
            } else if (key === "showVersion" &&
                       (value === "true" || value === "false"))
                next.showVersion = value;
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

    // Layout "brand": the classic DMS splash — distro logo, spinner and
    // branding strip, recoloured through the active palette.
    Column {
        visible: root.prefs.layout === "brand"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: -24
        spacing: 12

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: root.logoSource() !== "" ? root.logoSource()
                   : "file:///usr/share/icons/hicolor/256x256/apps/fedora-logo-icon.png"
            width: root.logoPx()
            height: root.logoPx()
            fillMode: Image.PreserveAspectFit
            smooth: true
        }

        Canvas {
            id: spinner
            anchors.horizontalCenter: parent.horizontalCenter
            width: 32
            height: 32
            antialiasing: true
            visible: root.prefs.layout === "brand"

            onPaint: {
                root.paintSpinner(getContext("2d"), width);
            }
        }
    }

    Column {
        visible: root.prefs.layout === "brand"
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 32
        spacing: 8

        Image {
            anchors.horizontalCenter: parent.horizontalCenter
            source: "file:///usr/share/quickshell/dms/assets/danklogo.svg"
            width: root.duxLogoPx()
            height: root.duxLogoPx()
            fillMode: Image.PreserveAspectFit
            smooth: true
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 2

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.prefs.title
                color: root.pal.text
                font.family: root.fontFamily()
                font.pixelSize: 14
                font.bold: true
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.dmsVersion
                color: root.pal.message
                font.family: root.fontFamily()
                font.pixelSize: 14
                visible: root.dmsVersion !== ""
            }
        }
    }

    Timer {
        interval: 16
        repeat: true
        running: root.started && root.prefs.enabled &&
                 (root.prefs.layout === "brand" ||
                  (root.prefs.indicator === "spinner" &&
                   root.prefs.layout !== "brand" && root.prefs.layout !== "bottom"))
        onTriggered: {
            root.angle = (root.angle + 8) % 360;
            spinner.requestPaint();
            floatSpinner.requestPaint();
        }
    }

    Process {
        id: dmsReady
        running: root.started && root.prefs.enabled
        command: ["sh", "-c", "i=0; while [ $i -lt 120 ]; do if timeout 1 dms ipc call theme getMode >/dev/null 2>&1; then sleep 0.5; exit 0; fi; i=$((i + 1)); sleep 0.25; done; exit 0"]
        stdout: StdioCollector {}
        stderr: StdioCollector {}
        onExited: Qt.quit()
    }

    Process {
        running: root.started &&
                 (root.prefs.layout === "brand" || root.showVersionText())
        command: ["dms", "version"]
        stdout: StdioCollector {
            onStreamFinished: {
                const match = /^dms\s+v(\S+)/.exec(text.trim());
                if (match)
                    root.dmsVersion = match[1];
            }
        }
        stderr: StdioCollector {}
    }

    // Layout "center": floating progress bar above the text block.
    Rectangle {
            visible: root.prefs.layout !== "brand" &&
                     root.prefs.layout !== "bottom" &&
                     root.prefs.indicator === "bar"
            width: Math.min(220, splash.width / 2)
            height: 4
            radius: 2
            color: root.indicatorColor()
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

        // Floating spinner for center/minimal layouts when indicator=spinner.
        Canvas {
            id: floatSpinner
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: -46
            width: 32
            height: 32
            antialiasing: true
            visible: root.prefs.layout !== "brand" &&
                     root.prefs.layout !== "bottom" &&
                     root.prefs.indicator === "spinner"

            onPaint: {
                root.paintSpinner(getContext("2d"), width);
            }
        }

        // Layout "bottom": full-width progress line pinned to the bottom edge.
        Rectangle {
            visible: root.prefs.layout === "bottom"
            width: splash.width
            height: 3
            color: root.indicatorColor()
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom

            Rectangle {
                height: parent.height
                width: parent.width * root.progress
                color: root.indicatorColor()
            }
        }

        Column {
            visible: root.prefs.layout !== "brand"
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: root.prefs.layout === "bottom" ? -24 : 8
            spacing: root.prefs.layout === "minimal" ? 6 : 10

            Image {
                anchors.horizontalCenter: parent.horizontalCenter
                source: root.logoSource()
                width: root.logoPx()
                height: root.logoPx()
                fillMode: Image.PreserveAspectFit
                smooth: true
                visible: source !== ""
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.prefs.title
                color: root.pal.text
                font.family: root.fontFamily()
                font.pixelSize: root.prefs.layout === "minimal" ? 20 : 26
                font.bold: true
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.prefs.message
                color: root.pal.message
                font.family: root.fontFamily()
                font.pixelSize: 14
                visible: root.prefs.layout !== "minimal" || root.prefs.message !== ""
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.dmsVersion
                color: root.pal.message
                font.family: root.fontFamily()
                font.pixelSize: 12
                visible: root.showVersionText() && root.dmsVersion !== ""
            }
        }
    }
}
