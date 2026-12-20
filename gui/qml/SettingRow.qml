import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: row

    property var style
    property string title: ""
    property string subtitle: ""
    property string glyphName: ""
    property bool last: false
    property bool hovered: rowArea.containsMouse
    // Sidebar search spotlight: Main.qml sets this to flash the matched row.
    property bool searchFlash: false
    // Per-row accent tone (DMS Settings style). Empty/transparent falls back
    // to the neutral group circle.
    property color tone: "transparent"
    property string group: ""
    // Smallest width the title/description column is allowed to get while the
    // controls sit beside it. Below that the controls move under the text.
    property real minTextWidth: 160
    // Some detail rows should keep value beside label and wrap instead.
    property bool canStack: true
    signal clicked()
    default property alias content: trailing.data

    readonly property real padH: row.style ? row.style.rowPaddingH : 18
    readonly property real gap: row.style ? row.style.spacingXL : 16
    readonly property bool hasIcon: row.glyphName.length > 0
    readonly property real iconBlock: row.hasIcon
        ? (row.style ? row.style.iconCircleSize : 36) + row.gap : 0
    // Side by side only when text, controls and padding all fit. Otherwise the
    // text column was squeezed to a few characters per line and buttons or
    // fields were clipped at the window edge.
    readonly property bool stacked: row.canStack && row.width > 0 && trailing.implicitWidth > 0 &&
        row.padH * 2 + row.iconBlock + row.minTextWidth + row.gap + trailing.implicitWidth
        > row.width

    Layout.fillWidth: true
    implicitHeight: Math.max(row.stacked ? 0 : (row.subtitle.length > 0 ? 72 : 56),
                             grid.implicitHeight + (row.stacked ? 28 : 24))

    Rectangle {
        anchors.fill: parent
        radius: row.style ? row.style.radiusXS : 4
        color: row.style ? row.style.alpha(row.style.onSurface,
                                          row.hovered ? 0.06 : 0)
                         : "transparent"
    }

    GridLayout {
        id: grid
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: row.padH
        anchors.rightMargin: row.padH
        columns: (row.hasIcon ? 1 : 0) + (row.stacked ? 1 : 2)
        columnSpacing: row.gap
        rowSpacing: row.style ? row.style.spacingM : 8

        Rectangle {
            visible: row.hasIcon
            Layout.preferredWidth: row.style ? row.style.iconCircleSize : 36
            Layout.preferredHeight: row.style ? row.style.iconCircleSize : 36
            Layout.alignment: Qt.AlignVCenter | Qt.AlignLeft
            radius: width / 2
            readonly property color resolvedTone: row.style
                ? row.style.iconTone(row.tone, row.group) : "#cac4cf"
            readonly property bool hasTone: row.tone.a > 0 || row.group.length > 0
            color: row.style
                   ? (hasTone ? row.style.alpha(resolvedTone, 0.14)
                              : row.style.groupCircle(row.group))
                   : "#36343a"

            DuxIcon {
                anchors.centerIn: parent
                name: row.glyphName
                size: row.style ? row.style.iconSize : 20
                color: row.style
                       ? (parent.hasTone ? parent.resolvedTone
                                         : row.style.onSurfaceVariant)
                       : "#cac4cf"
            }
        }

        ColumnLayout {
            id: textCol
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignVCenter
            spacing: row.style ? row.style.spacingXS : 2

            Label {
                visible: row.title.length > 0
                Layout.fillWidth: true
                text: row.title
                font.family: row.style ? row.style.fontFamily : ""
                font.pixelSize: 14
                font.weight: Font.Medium
                color: row.style ? row.style.onSurface : "#e6e0e9"
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            }

            Label {
                visible: row.subtitle.length > 0
                Layout.fillWidth: true
                text: row.subtitle
                font.family: row.style ? row.style.fontFamily : ""
                font.pixelSize: 12
                color: row.style ? row.style.onSurfaceVariant : "#cac4cf"
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            }
        }

        RowLayout {
            id: trailing
            // Beside the text the controls keep their natural width and hug
            // the right edge; stacked they get the whole row below the text.
            Layout.fillWidth: row.stacked
            Layout.columnSpan: row.stacked ? grid.columns : 1
            Layout.alignment: Qt.AlignVCenter
            spacing: row.style ? row.style.spacingM : 8

            Item {
                Layout.fillWidth: true
            }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: row.padH
        anchors.rightMargin: row.padH
        height: 1
        visible: !row.last
        color: row.style ? row.style.dividerColor : "#49454f"
    }

    Rectangle {
        id: flash
        anchors.fill: parent
        radius: row.style ? row.style.radiusXS : 4
        color: row.style ? row.style.alpha(row.style.primary, 0.25)
                         : "#ffffff33"
        opacity: row.searchFlash ? 1 : 0
        visible: opacity > 0
        z: 10

        Behavior on opacity {
            NumberAnimation { duration: 250 }
        }
    }

    Timer {
        id: flashTimer
        interval: 1800
        onTriggered: row.searchFlash = false
    }

    onSearchFlashChanged: {
        if (searchFlash)
            flashTimer.restart()
    }

    MouseArea {
        id: rowArea
        anchors.fill: parent
        hoverEnabled: true
        z: -1
        propagateComposedEvents: true
        onClicked: row.clicked()
    }
}
