import QtQuick
import QtQuick.Controls

// Metrics, roles, and state layers follow Dux DButton/DActionButton and Style/Shape.js:
// https://raw.githubusercontent.com/duxlabs-dev/dux-qml-common/master/DCommon/Widgets/DButton.qml
// https://raw.githubusercontent.com/duxlabs-dev/dux-qml-common/master/DCommon/Widgets/DActionButton.qml
// https://raw.githubusercontent.com/duxlabs-dev/dux-qml-common/master/DCommon/Common/Style.qml
// https://raw.githubusercontent.com/duxlabs-dev/dux-qml-common/master/DCommon/Common/Shape.js
Button {
    id: control

    property var style
    property string glyphName: ""
    property bool accent: false
    property bool quiet: false
    property string variant: ""
    property real maximumLabelWidth: Infinity

    readonly property string effectiveVariant: control.variant.length > 0
                                               ? control.variant
                                               : (control.accent ? "filled"
                                                                 : (control.quiet ? "text" : "tonal"))
    readonly property bool iconOnly: control.text.length === 0 && control.glyphName.length > 0
    readonly property real contentImplicitWidth: {
        let w = 0
        if (control.glyphName.length > 0) {
            w += control.iconSizeValue
            if (control.text.length > 0) {
                w += control.metric("buttonIconSpacing", 8)
            }
        }
        if (control.text.length > 0) {
            w += Math.min(labelItem.implicitWidth,
                          control.maximumLabelWidth)
        }
        return w
    }
    readonly property bool hasContainer: effectiveVariant === "filled" ||
                                         effectiveVariant === "tonal"
    readonly property real iconSizeValue: control.metric("buttonIconSize", 20)
    readonly property real paddingH: control.iconOnly
        ? (control.metric("iconButtonSize", 40) - control.iconSizeValue) / 2
        : control.metric("buttonPaddingH", 16)

    property real surfaceRadius: control.down
                                 ? control.metric("buttonPressedRadius", 8)
                                 : Math.min(control.width, control.height) / 2

    implicitWidth: control.iconOnly
                   ? control.metric("iconButtonSize", 40)
                   : Math.max(control.metric("buttonMinWidth", 58),
                              control.contentImplicitWidth + paddingH * 2)
    implicitHeight: control.iconOnly
                    ? control.metric("iconButtonSize", 40)
                    : control.metric("buttonHeight", 40)

    leftPadding: 0
    rightPadding: 0
    topPadding: 0
    bottomPadding: 0
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true

    Accessible.name: control.text.length > 0 ? control.text : control.glyphName

    HoverHandler {
        cursorShape: control.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
    }

    Behavior on surfaceRadius {
        NumberAnimation {
            duration: control.metric("stateLayerDuration", 150)
        }
    }

    function metric(name, fallback) {
        return control.style ? control.style[name] : fallback
    }

    function containerColor() {
        if (!control.style) {
            return "transparent"
        }
        if (!control.enabled) {
            return control.hasContainer ? control.style.disabledSurface : "transparent"
        }
        switch (control.effectiveVariant) {
        case "filled": return control.style.primary
        case "tonal": return control.style.secondaryContainer
        default: return "transparent"
        }
    }

    function labelColor() {
        if (!control.style) {
            return "#777777"
        }
        if (!control.enabled) {
            return control.style.disabledText
        }
        switch (control.effectiveVariant) {
        case "filled": return control.style.primaryText
        case "tonal": return control.style.onSecondaryContainer
        case "icon": return control.style.onSurfaceVariant
        case "outlined":
        case "text": return control.style.primary
        default: return control.style.primary
        }
    }

    function iconColor() {
        return control.labelColor()
    }

    function stateColor() {
        if (!control.style) {
            return "#777777"
        }
        return control.effectiveVariant === "icon"
               ? control.style.onSurfaceVariant
               : control.labelColor()
    }

    function layerOpacity() {
        if (!control.enabled || !control.style) {
            return 0
        }
        if (control.down) {
            return control.metric("stateLayerPressed", 0.10)
        }
        // visualFocus excludes pointer focus; Qt recommends it for key-only focus rings.
        // https://doc.qt.io/qt-5/qml-qtquick-controls2-control.html#visualFocus-prop
        if (control.visualFocus) {
            return control.metric("stateLayerFocus", 0.10)
        }
        return control.hovered ? control.metric("stateLayerHover", 0.08) : 0
    }

    contentItem: Item {}

    background: Item {
        Rectangle {
            id: focusRing
            z: 0
            anchors.fill: parent
            anchors.margins: -control.metric("focusRingOffset", 4)
            radius: Math.max(0, surface.radius + control.metric("focusRingOffset", 4))
            color: "transparent"
            border.width: control.visualFocus && control.enabled
                          ? control.metric("focusRingWidth", 2)
                          : 0
            border.color: control.style ? control.style.focusRingColor : "#6750a4"
            visible: border.width > 0
        }

        Rectangle {
            id: surface
            z: 1
            anchors.fill: parent
            radius: control.surfaceRadius
            color: control.containerColor()
            border.width: control.effectiveVariant === "outlined" && control.style ? 1 : 0
            border.color: control.style
                          ? (control.enabled ? control.style.outlineVariant
                                             : control.style.alpha(control.style.outline, 0.12))
                          : "transparent"
        }

        Rectangle {
            id: stateLayer
            z: 2
            anchors.fill: surface
            radius: surface.radius
            color: control.stateColor()
            opacity: control.layerOpacity()

            Behavior on opacity {
                NumberAnimation {
                    duration: control.metric("stateLayerDuration", 150)
                }
            }
        }
    }

    Row {
        id: contentRow
        z: 3
        anchors.centerIn: parent
        spacing: control.glyphName.length > 0 && control.text.length > 0
                 ? control.metric("buttonIconSpacing", 8)
                 : 0

        DuxIcon {
            visible: control.glyphName.length > 0
            name: control.glyphName
            size: control.iconSizeValue
            color: control.iconColor()
            anchors.verticalCenter: parent.verticalCenter
        }

        Label {
            id: labelItem
            visible: control.text.length > 0
            width: Math.min(implicitWidth, Math.max(0, control.maximumLabelWidth))
            text: control.text
            font.family: control.style ? control.style.fontFamily : ""
            font.pixelSize: 14
            font.weight: Font.Medium
            color: control.labelColor()
            elide: Text.ElideRight
            anchors.verticalCenter: parent.verticalCenter
        }
    }
}
