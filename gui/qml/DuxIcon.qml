import QtQuick 2.15
import QtGraphicalEffects 1.15

Item {
    id: icon

    property string name: ""
    property var style
    property color color: style ? style.onSurfaceVariant : "#cac4cf"
    property real size: 20

    implicitWidth: size
    implicitHeight: size

    Image {
        id: glyph
        anchors.fill: parent
        source: icon.path(icon.name)
        fillMode: Image.PreserveAspectFit
        smooth: true
        visible: false
    }

    ColorOverlay {
        anchors.fill: glyph
        source: glyph
        color: icon.color
    }

    function path(name) {
        switch (name) {
        case "overview":
        case "actions":
        case "splash":
        case "panel":
        case "inputs":
        case "binds":
        case "bluetooth":
        case "libreoffice":
        case "flatpak":
        case "kitty":
        case "kvantum":
        case "palette":
        case "status":
        case "version":
        case "refresh":
        case "search":
        case "language":
        case "clear":
        case "close":
        case "maximize":
        case "restore":
        case "chevron":
        case "back":
        case "down":
        case "check":
            return "qrc:/assets/icons/" + name + ".svg"
        default:
            return "qrc:/assets/icons/status.svg"
        }
    }
}
