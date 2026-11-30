import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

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
