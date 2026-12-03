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
    readonly property bool narrow: width < 460
    signal clicked()
    default property alias content: trailing.data

    Layout.fillWidth: true
    implicitHeight: Math.max(row.subtitle.length > 0 ? 72 : 56,
                             textCol.implicitHeight + 24)

    // Fixed-width controls (combo 200-260px, fields, steppers) overflow and
    // get clipped when the window is narrow. Cap them so layouts compress
    // them instead — combo labels already elide.
    function applyControlCaps() {
        const cap = row.narrow ? Math.max(120, row.width - 190) : 100000
        for (let i = 0; i < trailing.children.length; ++i) {
            const child = trailing.children[i]
            if (child && child.Layout) {
                child.Layout.maximumWidth = cap
            }
        }
    }

    Component.onCompleted: applyControlCaps()
    onWidthChanged: applyControlCaps()

    Rectangle {
        anchors.fill: parent
        radius: row.style ? row.style.radiusXS : 4
        color: row.style ? row.style.alpha(row.style.onSurface,
                                          row.hovered ? 0.06 : 0)
                         : "transparent"
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: row.style ? row.style.rowPaddingH : 18
        anchors.rightMargin: row.style ? row.style.rowPaddingH : 18
        spacing: row.style ? row.style.spacingXL : 16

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
            id: textCol
            Layout.fillWidth: true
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

        RowLayout {
            id: trailing
            Layout.fillWidth: true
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
