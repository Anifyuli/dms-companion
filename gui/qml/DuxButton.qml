import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Button {
    id: control

    property var style
    property string glyphName: ""
    property bool accent: false
    property bool quiet: false
    property string variant: ""

    readonly property string effectiveVariant: control.variant.length > 0
                                               ? control.variant
                                               : (control.accent ? "filled"
                                                                 : (control.quiet ? "text" : "tonal"))
    readonly property bool iconOnly: control.text.length === 0 && control.glyphName.length > 0

    implicitHeight: control.style ? control.style.buttonHeight : 40
    padding: 0

    function surfaceColor() {
        if (!control.style || !control.enabled) {
            return control.style ? control.style.alpha(control.style.onSurface, 0.04) : "#2b292f"
        }
        switch (control.effectiveVariant) {
        case "filled": return control.style.primary
        case "tonal": return control.style.alpha(control.style.primary, 0.18)
        case "outlined": return control.style.controlColor
        default: return "transparent"
        }
    }

    function labelColor() {
        if (!control.style || !control.enabled) {
            return control.style ? control.style.alpha(control.style.onSurface, 0.38) : "#777777"
        }
        switch (control.effectiveVariant) {
        case "filled": return control.style.primaryText
        case "tonal":
        case "outlined":
        case "text": return control.style.primary
        default: return control.style.onSurface
        }
    }

    function layerOpacity() {
        if (!control.enabled || !control.style) return 0
        if (control.down) return 0.12
        if (control.activeFocus) return 0.10
        return control.hovered ? 0.08 : 0
    }

    background: Rectangle {
        radius: control.implicitHeight / 2
        color: control.surfaceColor()
        border.width: !control.enabled || control.effectiveVariant !== "outlined" || !control.style
                      ? 0 : 1
        border.color: control.style ? control.style.alpha(control.style.primary, 0.55) : "transparent"

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: control.style ? control.style.alpha(control.style.onSurface,
                                                       control.layerOpacity())
                                 : "transparent"
        }
    }

    contentItem: RowLayout {
        anchors.fill: parent
        anchors.leftMargin: control.iconOnly ? 8 : 16
        anchors.rightMargin: control.iconOnly ? 8 : 16
        spacing: control.glyphName.length > 0 && control.text.length > 0 ? 8 : 0

        DuxIcon {
            visible: control.glyphName.length > 0
            name: control.glyphName
            size: control.iconOnly ? 24 : 18
            color: control.labelColor()
        }

        Label {
            visible: control.text.length > 0
            text: control.text
            font.family: control.style ? control.style.fontFamily : "Noto Sans"
            font.pixelSize: 14
            font.weight: Font.Medium
            color: control.labelColor()
            elide: Text.ElideRight
        }
    }
}
