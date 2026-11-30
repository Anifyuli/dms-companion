import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Item {
    id: pane

    property var style
    default property alias content: column.data

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: column.implicitHeight + (pane.style ? pane.style.panePadding * 2 : 48)
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        ColumnLayout {
            id: column
            width: Math.min(920, flick.width - (pane.style ? pane.style.panePadding * 2 : 48))
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: pane.style ? pane.style.panePadding : 24
            spacing: pane.style ? pane.style.cardGap : 20
        }
    }
}
