import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Keybind recorder. Empty binds show a placeholder field; click or press
// Space/Enter to record. Optional clear control is for DMS shortcuts only.
Rectangle {
    id: capture

    property var style
    property var tr
    property string combo: ""
    property bool recording: false
    property bool allowClear: false
    // Compositor binds the GUI cannot write (read-only providers) show the
    // current combo but refuse to start a new recording.
    property bool readOnly: false
    readonly property bool empty: combo === ""

    signal captured(string sequence)
    signal cleared()

    Layout.fillWidth: true
    Layout.preferredWidth: capture.empty ? 160 : 260
    implicitHeight: capture.style ? capture.style.searchHeight : 48
    opacity: capture.readOnly ? 0.55 : 1.0
    radius: capture.style ? capture.style.radiusM : 12
    color: capture.recording
           ? (capture.style ? capture.style.selectedContainer : "#36343a")
           : (capture.style ? capture.style.controlNestedColor : "#2b292f")
    border.width: capture.activeFocus || capture.recording ? 2 : 1
    border.color: capture.recording || capture.activeFocus
                  ? (capture.style ? capture.style.focusColor : "#6750a4")
                  : (capture.style ? capture.style.outlineVariant : "#49454f")

    Accessible.role: Accessible.Button
    Accessible.name: capture.recording ? capture.tr.t("recording")
                     : capture.empty ? capture.tr.t("add") : capture.combo
    focus: capture.recording
    activeFocusOnTab: true
    Keys.enabled: true

    function beginRecording() {
        if (capture.readOnly) {
            return
        }
        capture.recording = true
        capture.forceActiveFocus()
    }

    function keyName(key) {
        if (key >= Qt.Key_A && key <= Qt.Key_Z) {
            return String.fromCharCode(key)
        }
        if (key >= Qt.Key_0 && key <= Qt.Key_9) {
            return String.fromCharCode(key)
        }
        if (key >= Qt.Key_F1 && key <= Qt.Key_F12) {
            return "F" + (key - Qt.Key_F1 + 1)
        }
        switch (key) {
        case Qt.Key_PageUp: return "Page_Up"
        case Qt.Key_PageDown: return "Page_Down"
        case Qt.Key_Up: return "Up"
        case Qt.Key_Down: return "Down"
        case Qt.Key_Left: return "Left"
        case Qt.Key_Right: return "Right"
        case Qt.Key_Home: return "Home"
        case Qt.Key_End: return "End"
        case Qt.Key_Insert: return "Insert"
        case Qt.Key_Delete: return "Delete"
        case Qt.Key_Space: return "Space"
        case Qt.Key_Return: return "Enter"
        case Qt.Key_Enter: return "Enter"
        case Qt.Key_Tab: return "Tab"
        default: return ""
        }
    }

    Keys.onPressed: function(event) {
        if (event.key === Qt.Key_Escape && capture.recording) {
            capture.recording = false
            event.accepted = true
            return
        }
        if (!capture.recording && !capture.readOnly &&
            (event.key === Qt.Key_Return || event.key === Qt.Key_Space)) {
            capture.beginRecording()
            event.accepted = true
            return
        }
        if (!capture.recording) {
            return
        }
        const name = capture.keyName(event.key)
        if (name === "") {
            return
        }
        const parts = []
        if (event.modifiers & Qt.ControlModifier) parts.push("Ctrl")
        if (event.modifiers & Qt.AltModifier) parts.push("Alt")
        if (event.modifiers & Qt.ShiftModifier) parts.push("Shift")
        if (event.modifiers & Qt.MetaModifier) parts.push("Mod")
        parts.push(name)
        capture.combo = parts.join("+")
        capture.recording = false
        capture.captured(capture.combo)
        event.accepted = true
    }

    MouseArea {
        anchors.fill: parent
        z: 0
        enabled: !capture.readOnly && !companion.busy && !capture.recording
        cursorShape: Qt.PointingHandCursor
        onClicked: capture.beginRecording()
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 8
        z: 1
        spacing: capture.style ? capture.style.spacingM : 8

        Label {
            Layout.fillWidth: true
            text: capture.recording ? capture.tr.t("recording")
                  : capture.empty ? capture.tr.t("add") : capture.combo
            font.family: capture.style ? capture.style.monoFontFamily : "monospace"
            font.pixelSize: 13
            color: capture.recording
                   ? (capture.style ? capture.style.primary : "#d0bcff")
                   : capture.empty
                     ? (capture.style ? capture.style.onSurfaceVariant : "#9a958f")
                     : (capture.style ? capture.style.onSurface : "#e6e0e9")
            elide: Text.ElideMiddle
            horizontalAlignment: Text.AlignHCenter
        }

        Rectangle {
            id: clearButton
            visible: !capture.recording && capture.allowClear && !capture.empty
            Layout.preferredWidth: 32
            Layout.preferredHeight: 32
            radius: 16
            Accessible.role: Accessible.Button
            Accessible.name: capture.tr ? capture.tr.t("remove") : "Remove"
            color: clearArea.pressed
                   ? (capture.style ? capture.style.pressColor : "#3c3836")
                   : (capture.style ? capture.style.alpha(capture.style.onSurfaceVariant, 0.12)
                                    : "#36343a")

            DuxIcon {
                anchors.centerIn: parent
                name: "clear"
                size: 18
                color: capture.style ? capture.style.onSurfaceVariant : "#cac4cf"
            }

            MouseArea {
                id: clearArea
                anchors.fill: parent
                enabled: !companion.busy
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    capture.combo = ""
                    capture.cleared()
                }
            }
        }
    }

}
