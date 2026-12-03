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
    signal clicked()
    default property alias content: trailing.data

    // Narrow rows stack the controls below the title instead of squeezing
    // them — the same pattern the Actions page uses for its status pills.
    readonly property bool narrow: width < 600
    readonly property real sideGap: style ? style.spacingXL : 16
    readonly property real padV: 14

    function syncLayout() {
        trailing.parent = row.narrow ? outerColumn : topRow
        spacerItem.visible = !row.narrow
    }

    Component.onCompleted: syncLayout()
    onNarrowChanged: syncLayout()
    onWidthChanged: syncLayout()

    implicitHeight: row.narrow
                   ? topRow.implicitHeight + outerColumn.spacing +
                     trailing.implicitHeight + padV * 2
                   : Math.max(row.subtitle.length > 0 ? 72 : 56,
                              titleCol.implicitHeight + padV * 2)

    Rectangle {
        anchors.fill: parent
        radius: row.style ? row.style.radiusXS : 4
        color: row.style ? row.style.alpha(row.style.onSurface,
                                          row.hovered ? 0.06 : 0)
                         : "transparent"
    }

    ColumnLayout {
        id: outerColumn
        anchors.fill: parent
        spacing: row.style ? row.style.spacingM : 8

        RowLayout {
            id: topRow
            Layout.fillWidth: true
            spacing: row.sideGap

            Rectangle {
                visible: row.glyphName.length > 0
                Layout.preferredWidth: row.style ? row.style.iconCircleSize : 36
                Layout.preferredHeight: row.style ? row.style.iconCircleSize : 36
                radius: width / 2
                color: row.style ? row.style.groupCircle("") : "#36343a"

                DuxIcon {
                    anchors.centerIn: parent
                    name: row.glyphName
                    size: row.style ? row.style.iconSize : 20
                    color: row.style ? row.style.onSurfaceVariant : "#cac4cf"
                }
            }

            ColumnLayout {
                id: titleCol
                Layout.fillWidth: !row.narrow
                Layout.fillHeight: true
                spacing: row.style ? row.style.spacingXS : 2

                Label {
                    Layout.fillWidth: true
                    text: row.title
                    font.family: row.style ? row.style.fontFamily : ""
                    font.pixelSize: 14
                    font.weight: Font.Medium
                    color: row.style ? row.style.onSurface : "#e6e0e9"
                    elide: Text.ElideRight
                }

                Label {
                    visible: row.subtitle.length > 0
                    Layout.fillWidth: true
                    text: row.subtitle
                    font.family: row.style ? row.style.fontFamily : ""
                    font.pixelSize: 12
                    color: row.style ? row.style.onSurfaceVariant : "#cac4cf"
                    wrapMode: Text.Wrap
                }
            }
        }
    }

    RowLayout {
        id: trailing
        // Parent is assigned dynamically by syncLayout(): topRow when wide,
        // outerColumn (second line, full width) when narrow.
        Layout.fillWidth: true
        spacing: row.style ? row.style.spacingM : 8

        Item {
            id: spacerItem
            Layout.fillWidth: true
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: row.style ? row.style.rowPaddingH : 18
        anchors.rightMargin: row.style ? row.style.rowPaddingH : 18
        height: 1
        visible: !row.last
        color: row.style ? row.style.dividerColor : "#49454f"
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
