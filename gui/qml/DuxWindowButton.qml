import QtQuick 2.15
import QtQuick.Controls 2.15

// DMS Settings-style header button: 32px circle (radius 16), 20px monochrome
// glyph matching the header refresh icon, neutral state layer, keyboard-only
// focus ring. Close stays muted.
Button {
    id: button

    property var style
    property string glyphName: ""
    property bool muted: false

    width: 32
    height: 32
    implicitWidth: 32
    implicitHeight: 32
    padding: 0
    leftPadding: 0
    rightPadding: 0
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true
    focusPolicy: Qt.TabFocus

    Accessible.role: Accessible.Button
    Accessible.name: button.glyphName

    background: Rectangle {
        width: 32
        height: 32
        implicitWidth: 32
        implicitHeight: 32
        radius: 16
        // DMS DWindowHeader: ghost buttons, but Close keeps a filled
        // secondaryContainer surface with a contrasting glyph.
        color: !button.style ? "transparent"
               : button.muted ? button.style.secondaryContainer
               : "transparent"

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: !button.style ? "transparent"
                   : button.down ? button.style.pressColor
                   : button.hovered ? button.style.hoverColor
                   : "transparent"
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: -2
            radius: parent.radius + 2
            color: "transparent"
            border.width: button.visualFocus && button.enabled && button.style ? 2 : 0
            border.color: button.style ? button.style.focusRingColor : "#6750a4"
            visible: border.width > 0
        }
    }

    // Button sizes its contentItem to the full control. Wrap the glyph so the
    // icon keeps its own 14px box instead of being stretched and blurred to 32px.
    contentItem: Item {
        DuxIcon {
            anchors.centerIn: parent
            name: button.glyphName
            size: 20
            color: !button.style ? "#cac4cf"
                   : button.muted
                     ? (button.style.isLight ? button.style.onSecondaryContainer
                                              : "#f2f3f5")
                   : button.style.onSurfaceVariant
        }
    }
}
