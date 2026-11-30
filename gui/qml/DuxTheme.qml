import QtQml 2.15

QtObject {
    id: theme

    property var source: ({})

    readonly property bool isLight: String(source.mode || "dark") === "light"

    readonly property real sidebarWidth: 320
    readonly property real paneMargin: 12
    readonly property real panePadding: 24
    readonly property real cardGap: 20
    readonly property real spacingXS: 4
    readonly property real spacingS: 8
    readonly property real spacingM: 12
    readonly property real spacingL: 16
    readonly property real spacingXL: 24
    readonly property real radiusXS: 4
    readonly property real radiusM: 12
    readonly property real radiusL: 16

    readonly property color black: "#000000"

    property color primary: source.primary || (isLight ? "#6750a4" : "#d0bcff")
    property color primaryText: source.primaryText || (isLight ? "#ffffff" : "#381e72")
    property color surface: source.surface || (isLight ? "#fef7ff" : "#141218")
    property color surfaceText: source.surfaceText || (isLight ? "#1d1b20" : "#e6e0e9")
    property color surfaceVariant: source.surfaceVariant || (isLight ? "#e7e0eb" : "#49454e")
    property color surfaceVariantText: source.surfaceVariantText || (isLight ? "#49454e" : "#cac4cf")
    property color background: source.background || (isLight ? "#fef7ff" : "#141218")
    property color outline: source.outline || (isLight ? "#7a757f" : "#948f99")
    property color surfaceContainer: source.surfaceContainer || (isLight ? "#f2ecf4" : "#211f24")
    property color surfaceContainerHigh: source.surfaceContainerHigh || (isLight ? "#ebe4ee" : "#2b292f")
    property color surfaceContainerHighest: source.surfaceContainerHighest || (isLight ? "#ddd5e0" : "#36343a")

    readonly property color onSurface: surfaceText
    readonly property color onSurfaceVariant: surfaceVariantText

    readonly property color paneColor: isLight ? background : surfaceContainer
    readonly property color sidebarColor: isLight ? surfaceContainer : background
    readonly property color rowColor: isLight ? "#ffffff" : surfaceContainerHigh
    readonly property color controlColor: isLight ? surfaceContainer : surfaceContainerHighest
    readonly property color selectedContainer: alpha(primary, isLight ? 0.14 : 0.24)
    readonly property color selectedText: isLight ? primaryText : primary
    readonly property color iconCircle: alpha(primary, isLight ? 0.12 : 0.20)
    readonly property color hoverColor: alpha(onSurface, 0.08)
    readonly property color pressColor: alpha(onSurface, 0.12)
    readonly property color borderColor: alpha(outline, 0.18)
    readonly property color dividerColor: alpha(outline, 0.16)
    readonly property color focusColor: primary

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
}
