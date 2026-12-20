import QtQuick

// DMS DWindowHeader window button: a perfect 32px circle (radius 16) with a
// 16px monochrome glyph, transparent ghost surface and a neutral state layer.
// Hover/press visuals AND the click area are clipped to the circle — a plain
// Button would give a rectangular hit region and could render the state layer
// as a stadium on fractional-scale outputs.
Item {
    id: button

    property var style
    property string glyphName: ""
    property bool hovered: false
    property bool pressed: false

    signal clicked()

    width: 32
    height: 32
    implicitWidth: 32
    implicitHeight: 32
    activeFocusOnTab: true

    Accessible.role: Accessible.Button
    Accessible.name: button.glyphName

    function insideCircle(x, y) {
        const dx = x - width / 2
        const dy = y - height / 2
        const r = Math.min(width, height) / 2
        return dx * dx + dy * dy <= r * r
    }

    Rectangle {
        anchors.fill: parent
        radius: 16
        color: "transparent"

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: !button.style ? "transparent"
                   : button.pressed ? button.style.pressColor
                   : button.hovered ? button.style.hoverColor
                   : "transparent"
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: -2
            radius: parent.radius + 2
            color: "transparent"
            border.width: button.activeFocus && button.style ? 2 : 0
            border.color: button.style ? button.style.focusRingColor : "#6750a4"
            visible: border.width > 0
        }

        DuxIcon {
            anchors.centerIn: parent
            name: button.glyphName
            size: 16
            color: button.style ? button.style.onSurfaceVariant : "#cac4cf"
        }
    }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onPositionChanged: function(mouse) {
            button.hovered = insideCircle(mouse.x, mouse.y)
        }
        onExited: {
            button.hovered = false
            button.pressed = false
        }
        onPressed: function(mouse) {
            if (insideCircle(mouse.x, mouse.y)) {
                button.pressed = true
                mouse.accepted = true
            } else {
                mouse.accepted = false
            }
        }
        onReleased: function(mouse) {
            const wasPressed = button.pressed
            button.pressed = false
            if (wasPressed && insideCircle(mouse.x, mouse.y))
                button.clicked()
        }
    }

    Keys.onReturnPressed: button.clicked()
    Keys.onEnterPressed: button.clicked()
    Keys.onSpacePressed: button.clicked()
}
