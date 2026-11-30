import QtQuick
import QtQml

QtObject {
    id: theme

    property var source: ({})

    readonly property bool isLight: String(source.mode || "dark") === "light"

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
    property color rawPrimary: source.primary || (isLight ? "#6750a4" : "#d0bcff")
    property color primary: rawPrimary
    property color primaryText: source.primaryText || (isLight ? "#ffffff" : "#1b1b1b")
    property color primaryContainer: source.primaryContainer || (isLight ? "#eaddff" : "#4f378b")
    property color secondary: source.secondary || (isLight ? "#7d5260" : "#cfc4e1")

    readonly property color hostSurface: source.background || (isLight ? "#fbf1c7" : "#141218")
    readonly property color paneSurface: source.surface || (isLight ? "#f2e5bc" : "#1b191e")
    readonly property color cardSurface: source.surfaceContainer || (isLight ? "#f4e8be" : "#211f24")
    readonly property color chipSurface: source.surfaceContainerHigh || (isLight ? "#eee0b7" : "#2b292f")
    readonly property color chipSurfaceNested: source.surfaceContainerHighest || (isLight ? "#ddccab" : "#36343a")
    property color surfaceTint: source.surfaceTint || chipSurfaceNested
    property color secondaryContainer: source.secondaryContainer || surfaceTint
    readonly property color onSecondaryContainer: readableOn(secondaryContainer)
    readonly property color recessSurface: source.surfaceVariant || (isLight ? "#fbf1c7" : "#0f0e11")

    readonly property color onSurface: source.surfaceText || (isLight ? "#4f3829" : "#e6e0e9")
    readonly property color onSurfaceVariant: source.surfaceVariantText || (isLight ? "#654735" : "#cac4cf")
    readonly property color outline: source.outline || (isLight ? "#7c6f64" : "#49454f")

    readonly property color paneColor: paneSurface
    readonly property color sidebarColor: hostSurface
    readonly property color rowColor: cardSurface
    readonly property color controlColor: chipSurface
    readonly property color controlNestedColor: chipSurfaceNested

    readonly property color outlineVariant: alpha(outline, 0.5)
    readonly property color disabledSurface: alpha(onSurface, 0.10)
    readonly property color disabledText: alpha(onSurface, 0.38)

    readonly property color selectedContainer: alpha(primary, 0.18)
    readonly property color selectedPill: chipSurfaceNested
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
        case "input": return "#8ab4f8"
        case "integrations": return "#81c995"
        case "about": return "#e8c07d"
        default: return primary
        }
    }

    function groupCircle(group) {
        return alpha(groupAccent(group), 0.18)
    }
}
