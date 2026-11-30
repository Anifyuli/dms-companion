import QtQml 2.15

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
    readonly property real headerHeight: 72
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
    readonly property real radiusM: 12
    readonly property real radiusL: 16
    readonly property real iconCircleSize: 36
    readonly property real iconSize: 20
    readonly property real buttonHeight: 40
    readonly property real toggleWidth: 52
    readonly property real toggleHeight: 32

    readonly property string fontFamily: "Noto Sans"
    readonly property string monoFontFamily: "monospace"

    readonly property color black: "#000000"

    // Accent comes from live DMS config; surface tokens stay Dux-dark.
    property color rawPrimary: source.primary || (isLight ? "#6750a4" : "#d0bcff")
    property color primary: isLight ? blend(rawPrimary, "#ffffff", 0.35) : rawPrimary
    property color primaryText: source.primaryText || (isLight ? "#ffffff" : "#1b1b1b")
    property color secondary: source.secondary || (isLight ? "#7d5260" : "#cfc4e1")

    readonly property color hostSurface: "#141218"
    readonly property color paneSurface: "#1b191e"
    readonly property color cardSurface: "#211f24"
    readonly property color chipSurface: "#2b292f"
    readonly property color chipSurfaceNested: "#36343a"
    readonly property color recessSurface: "#0f0e11"

    readonly property color onSurface: "#e6e0e9"
    readonly property color onSurfaceVariant: "#cac4cf"
    readonly property color outline: "#49454f"

    readonly property color paneColor: paneSurface
    readonly property color sidebarColor: hostSurface
    readonly property color rowColor: cardSurface
    readonly property color controlColor: chipSurface
    readonly property color controlNestedColor: chipSurfaceNested

    readonly property color selectedContainer: alpha(primary, 0.18)
    readonly property color selectedPill: chipSurfaceNested
    readonly property color selectedText: primary
    readonly property color hoverColor: alpha(onSurface, 0.08)
    readonly property color pressColor: alpha(onSurface, 0.12)
    readonly property color focusColor: alpha(primary, 0.55)
    readonly property color borderColor: alpha(outline, 0.55)
    readonly property color dividerColor: alpha(outline, 0.62)

    function alpha(colorValue, amount) {
        return Qt.rgba(colorValue.r, colorValue.g, colorValue.b, amount)
    }

    function blend(first, second, amount) {
        return Qt.rgba(
            first.r * (1 - amount) + second.r * amount,
            first.g * (1 - amount) + second.g * amount,
            first.b * (1 - amount) + second.b * amount,
            first.a * (1 - amount) + second.a * amount
        )
    }

    function groupAccent(group) {
        switch (group) {
        case "workspace": return primary
        case "appearance": return secondary
        case "input": return "#8ab4f8"
        case "integrations": return "#81c995"
        default: return primary
        }
    }

    function groupCircle(group) {
        return alpha(groupAccent(group), 0.18)
    }
}
