import QtQuick
import QtQml

import "DuxTonal.js" as Tonal

QtObject {
    id: theme

    property var source: ({})

    readonly property bool isLight: String(source.mode || "dark") === "light"

    function colorChannels(value) {
        const match = /^#([0-9a-fA-F]{6})$/.exec(String(value || ""))
        if (!match)
            return null
        const hex = match[1]
        return {
            r: parseInt(hex.substring(0, 2), 16) / 255,
            g: parseInt(hex.substring(2, 4), 16) / 255,
            b: parseInt(hex.substring(4, 6), 16) / 255,
            a: 1
        }
    }

    function blendColors(first, second, ratio) {
        return {
            r: first.r * (1 - ratio) + second.r * ratio,
            g: first.g * (1 - ratio) + second.g * ratio,
            b: first.b * (1 - ratio) + second.b * ratio,
            a: 1
        }
    }

    // DMS Theme.qml derives host/card/chip surfaces from the raw palette
    // through Tonal.surfaceLadder; mirror that so cards sit a tone below the
    // window host exactly like Dux Settings.
    readonly property var surfaceRoles: {
        const surface = colorChannels(source.surface)
        const container = colorChannels(source.surfaceContainer)
        const high = colorChannels(source.surfaceContainerHigh)
        const highest = colorChannels(source.surfaceContainerHighest)
        if (!surface || !container || !high || !highest)
            return null
        const low = colorChannels(source.surfaceContainerLow) ||
                    blendColors(surface, container, 0.667)
        return Tonal.surfaceLadder(surface, low, container, high, highest)
    }

    // Dux Settings metrics.
    readonly property real sidebarWidth: 336
    readonly property real paneMargin: 12
    readonly property real panePadding: 24
    readonly property real pagePaddingH: 40
    readonly property real pagePaddingV: 28
    readonly property real contentMaxWidth: 920
    readonly property real headerHeight: 64
    readonly property real windowInset: 12
    readonly property real headerFontSize: 16
    readonly property real pageTitleFontSize: 20
    readonly property real headerIconSize: 20
    readonly property real searchHeight: 48
    readonly property real sidebarRowHeight: 56
    readonly property real rowPaddingH: 18
    readonly property real rowPaddingV: 16
    readonly property real cardGap: 16
    readonly property real groupGap: 16
    readonly property real spacingXS: 2
    readonly property real spacingS: 4
    readonly property real spacingM: 8
    readonly property real spacingL: 12
    readonly property real spacingXL: 16
    readonly property real spacingXXL: 24
    readonly property real radiusXS: 4
    readonly property real radiusS: 8
    readonly property real radiusM: 12
    readonly property real radiusL: 16
    readonly property real iconCircleSize: 36
    readonly property real iconSize: 20
    readonly property real buttonHeight: 40
    readonly property real buttonMinWidth: 58
    readonly property real buttonPaddingH: 16
    readonly property real buttonIconSize: 20
    readonly property real buttonIconSpacing: 8
    readonly property real buttonPressedRadius: radiusS
    readonly property real iconButtonSize: 40
    readonly property real focusRingWidth: 2
    readonly property real focusRingOffset: 4
    readonly property real stateLayerHover: 0.08
    readonly property real stateLayerFocus: 0.10
    readonly property real stateLayerPressed: 0.10
    readonly property int stateLayerDuration: 150
    readonly property real toggleWidth: 52
    readonly property real toggleHeight: 32

    readonly property string fontFamily: ""
    readonly property string monoFontFamily: "monospace"

    readonly property color black: "#000000"
    readonly property color white: "#ffffff"

    // Accent and surfaces come from live DMS config; fallbacks keep the Dux shape.
    property color rawPrimary: source.primary || (isLight ? "#45707a" : "#d0bcff")
    property color primary: rawPrimary
    property color primaryText: source.primaryText || (isLight ? "#f8f1de" : "#1b1b1b")
    property color primaryContainer: source.primaryContainer || (isLight ? "#56828d" : "#4f378b")
    property color secondary: source.secondary || (isLight ? "#a85a26" : "#cfc4e1")

    // DMS surface ladder: host floats over the desktop, cards sit inside it,
    // chips inside cards. Falls back to the raw theme roles when the palette
    // is incomplete.
    readonly property color hostSurface: surfaceRoles ? surfaceRoles.host
        : (source.background || (isLight ? "#e9d9ae" : "#141218"))
    readonly property color paneSurface: surfaceRoles ? surfaceRoles.host
        : (source.surface || (isLight ? "#f6ebc9" : "#1b191e"))
    readonly property color cardSurface: surfaceRoles ? surfaceRoles.card
        : (source.surfaceContainer || (isLight ? "#eee2b8" : "#211f24"))
    readonly property color chipSurface: surfaceRoles ? surfaceRoles.chip
        : (source.surfaceContainerHigh || (isLight ? "#e6d5a9" : "#2b292f"))
    readonly property color chipSurfaceNested: surfaceRoles ? surfaceRoles.nested
        : (source.surfaceContainerHighest || (isLight ? "#dcc693" : "#36343a"))
    property color surfaceTint: source.surfaceTint || (isLight ? "#e0d3ac" : chipSurfaceNested)
    property color secondaryContainer: source.secondaryContainer || surfaceTint
    readonly property color onSecondaryContainer: readableOn(secondaryContainer)
    readonly property color recessSurface: source.surfaceVariant || (isLight ? "#f3e7bd" : "#0f0e11")

    readonly property color onSurface: source.surfaceText || (isLight ? "#4f3829" : "#e6e0e9")
    readonly property color onSurfaceVariant: source.surfaceVariantText || (isLight ? "#6d5136" : "#cac4cf")
    readonly property color outline: source.outline || (isLight ? "#a68f6b" : "#49454f")

    readonly property color paneColor: paneSurface
    readonly property color sidebarColor: hostSurface
    readonly property color rowColor: cardSurface
    readonly property color controlColor: chipSurface
    readonly property color controlNestedColor: chipSurfaceNested

    readonly property color outlineVariant: alpha(outline, 0.5)
    readonly property color disabledSurface: alpha(onSurface, 0.10)
    // Keep disabled readable (icon silhouettes were too faint at 0.38).
    readonly property color disabledText: alpha(onSurface, 0.60)

    // DMS marks the selected row with an opaque accent-tinted container
    // (Theme.selectedContainer), not a darker surface drop — on light themes
    // the nested chip tone sits BELOW the card and reads as "inactive". The
    // accent is pre-lightened so the tint stays a pastel lift, not a mud.
    readonly property color selectedContainer: isLight
        ? mixColor(cardSurface, mixColor(primary, white, 0.55), 0.5)
        : mixColor(cardSurface, primary, 0.22)
    readonly property color selectedPill: selectedContainer
    readonly property color selectedText: primary
    readonly property color hoverColor: alpha(onSurface, 0.08)
    readonly property color pressColor: alpha(onSurface, 0.12)
    readonly property color focusColor: alpha(primary, 0.55)
    readonly property color focusRingColor: primary
    readonly property color borderColor: alpha(outline, 0.55)
    readonly property color dividerColor: alpha(outline, 0.62)

    function alpha(colorValue, amount) {
        return Qt.rgba(colorValue.r, colorValue.g, colorValue.b, amount)
    }

    function mixColor(first, second, ratio) {
        return Qt.rgba(first.r * (1 - ratio) + second.r * ratio,
                       first.g * (1 - ratio) + second.g * ratio,
                       first.b * (1 - ratio) + second.b * ratio, 1)
    }

    function channelLuminance(channel) {
        return channel <= 0.04045
               ? channel / 12.92
               : Math.pow((channel + 0.055) / 1.055, 2.4)
    }

    function luminance(colorValue) {
        return 0.2126 * channelLuminance(colorValue.r) +
               0.7152 * channelLuminance(colorValue.g) +
               0.0722 * channelLuminance(colorValue.b)
    }

    function readableOn(colorValue) {
        return luminance(colorValue) > 0.18 ? black : white
    }

    function groupAccent(group) {
        switch (group) {
        case "workspace": return primary
        case "appearance": return secondary
        case "input": return "#a9c6e4"
        case "integrations": return "#b7dcc6"
        case "about": return "#e2cfa4"
        default: return primary
        }
    }

    function groupCircle(group) {
        return alpha(groupAccent(group), 0.18)
    }

    // Sidebar icons stay colorful like DMS Settings: each page carries its
    // own tone; on light themes it is pulled toward onSurface so the hue
    // stays readable instead of washing out.
    function iconTone(tone, group) {
        const base = tone.a > 0 ? tone : groupAccent(group)
        return mixColor(base, onSurface, isLight ? 0.3 : 0.12)
    }
}
