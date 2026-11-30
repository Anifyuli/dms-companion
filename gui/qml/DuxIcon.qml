import QtQuick 2.15

Item {
    id: icon

    property string name: ""
    property color color: "#6750a4"
    property real size: 20

    implicitWidth: size
    implicitHeight: size

    Text {
        anchors.centerIn: parent
        text: icon.glyph(icon.name)
        font.family: "Noto Sans Symbols 2"
        font.pixelSize: icon.size
        color: icon.color
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    function glyph(name) {
        switch (name) {
        case "overview": return "▦"
        case "actions": return "⚡"
        case "splash": return "✦"
        case "panel": return "▭"
        case "inputs": return "⌨"
        case "binds": return "↷"
        case "libreoffice": return "▤"
        case "status": return "◉"
        case "refresh": return "↻"
        case "search": return "⌕"
        case "language": return "文"
        case "clear": return "×"
        case "chevron": return "›"
        case "back": return "‹"
        case "down": return "⌄"
        case "check": return "✓"
        default: return "•"
        }
    }
}
