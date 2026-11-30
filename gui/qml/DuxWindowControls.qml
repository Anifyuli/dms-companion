import QtQuick 2.15
import QtQuick.Window 2.15

// Frameless-window behavior follows DMS DWindowHeader/FloatingWindowControls:
// system drag, double-click maximize, and eight resize edges.
Item {
    id: controls

    anchors.fill: parent

    property var targetWindow: null
    property real edgeSize: 4

    readonly property bool resizable: targetWindow &&
        (targetWindow.minimumWidth !== targetWindow.maximumWidth ||
         targetWindow.minimumHeight !== targetWindow.maximumHeight)
    readonly property bool maximized: targetWindow && targetWindow.visibility === Window.Maximized

    function startMove() {
        if (targetWindow && typeof targetWindow.startSystemMove === "function") {
            targetWindow.startSystemMove()
        }
    }

    function toggleMaximize() {
        if (!controls.resizable || !targetWindow) {
            return
        }
        targetWindow.visibility = controls.maximized ? Window.Windowed : Window.Maximized
    }

    function startResize(edges) {
        if (controls.resizable && typeof targetWindow.startSystemResize === "function") {
            targetWindow.startSystemResize(edges)
        }
    }

    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: controls.edgeSize
        anchors.rightMargin: controls.edgeSize
        height: controls.edgeSize
        visible: controls.resizable
        cursorShape: Qt.SizeVerCursor
        onPressed: controls.startResize(Qt.TopEdge)
    }

    MouseArea {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: controls.edgeSize
        anchors.topMargin: controls.edgeSize
        anchors.bottomMargin: controls.edgeSize
        visible: controls.resizable
        cursorShape: Qt.SizeHorCursor
        onPressed: controls.startResize(Qt.LeftEdge)
    }

    MouseArea {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: controls.edgeSize
        anchors.topMargin: controls.edgeSize
        anchors.bottomMargin: controls.edgeSize
        visible: controls.resizable
        cursorShape: Qt.SizeHorCursor
        onPressed: controls.startResize(Qt.RightEdge)
    }

    MouseArea {
        anchors.left: parent.left
        anchors.top: parent.top
        width: controls.edgeSize
        height: controls.edgeSize
        visible: controls.resizable
        cursorShape: Qt.SizeFDiagCursor
        onPressed: controls.startResize(Qt.LeftEdge | Qt.TopEdge)
    }

    MouseArea {
        anchors.right: parent.right
        anchors.top: parent.top
        width: controls.edgeSize
        height: controls.edgeSize
        visible: controls.resizable
        cursorShape: Qt.SizeBDiagCursor
        onPressed: controls.startResize(Qt.RightEdge | Qt.TopEdge)
    }

    MouseArea {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: controls.edgeSize
        anchors.rightMargin: controls.edgeSize
        height: controls.edgeSize
        visible: controls.resizable
        cursorShape: Qt.SizeVerCursor
        onPressed: controls.startResize(Qt.BottomEdge)
    }

    MouseArea {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        width: controls.edgeSize
        height: controls.edgeSize
        visible: controls.resizable
        cursorShape: Qt.SizeBDiagCursor
        onPressed: controls.startResize(Qt.LeftEdge | Qt.BottomEdge)
    }

    MouseArea {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: controls.edgeSize
        height: controls.edgeSize
        visible: controls.resizable
        cursorShape: Qt.SizeFDiagCursor
        onPressed: controls.startResize(Qt.RightEdge | Qt.BottomEdge)
    }
}
