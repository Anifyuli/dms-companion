import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: pane

    property var style
    default property alias content: column.data

    readonly property real horizontalPadding: pane.style ? pane.style.pagePaddingH : 40
    readonly property real verticalPadding: pane.style ? pane.style.pagePaddingV : 28

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: column.implicitHeight + pane.verticalPadding * 2
        clip: true
        boundsBehavior: Flickable.StopAtBounds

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
