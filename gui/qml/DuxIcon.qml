import QtQuick
import QtQuick.Effects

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

    MultiEffect {
        anchors.fill: glyph
        source: glyph
        colorization: 1.0
        colorizationColor: icon.color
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
        case "schedule":
        case "text_fields":
        case "clear":
        case "close":
        case "maximize":
        case "fullscreen":
        case "restore":
        case "fullscreen_exit":
        case "chevron":
        case "back":
        case "forward":
        case "down":
        case "check":
        case "content_copy":
        case "delete":
        case "power":
        case "rule":
        case "download":
        case "sync_alt":
        case "image":
        case "reset":
        case "add":
            if (name === "fullscreen")
                return "qrc:/assets/icons/maximize.svg"
            if (name === "fullscreen_exit")
                return "qrc:/assets/icons/fullscreen_exit.svg"
            return "qrc:/assets/icons/" + name + ".svg"
        default:
            return "qrc:/assets/icons/status.svg"
        }
    }
}
