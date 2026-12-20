import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: pane

    property var style
    default property alias content: column.data

    // Page margins shrink with the window: 40px side margins leave almost
    // nothing for the content in a 500-700px wide window.
    readonly property real horizontalPadding: pane.width < 560 ? 14
        : pane.width < 760 ? 20
        : (pane.style ? pane.style.pagePaddingH : 40)
    readonly property real verticalPadding: pane.height < 520 ? 16
        : (pane.style ? pane.style.pagePaddingV : 28)

    Flickable {
        id: flick
        objectName: "settingsFlick"
        anchors.fill: parent
        contentWidth: width
        contentHeight: column.implicitHeight + pane.verticalPadding * 2
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        // Visible when the page is taller than the window, so cut-off content
        // is recognisable as scrollable.
        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        // Flickable ignores the mouse wheel; without this the bottom of
        // long pages (Splash, Status) is unreachable and looks clipped.
        WheelHandler {
            onWheel: function(event) {
                const maxY = Math.max(0, flick.contentHeight - flick.height)
                flick.contentY = Math.max(
                    0, Math.min(maxY,
                                flick.contentY - event.angleDelta.y / 2))
                event.accepted = true
            }
        }

        ColumnLayout {
            id: column
            width: Math.min(pane.style ? pane.style.contentMaxWidth : 920,
                            flick.width - pane.horizontalPadding * 2)
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: pane.verticalPadding
            spacing: pane.style ? pane.style.groupGap : 16
        }
    }
}
