import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

// Page name and description live with the page content, not the window header.
Item {
    id: heading

    property var style
    property var tr
    property string titleKey: ""
    property string hint: ""

    Layout.fillWidth: true
    implicitHeight: column.implicitHeight

    Column {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        spacing: heading.style ? heading.style.spacingXS : 2

        Label {
            width: parent.width
            text: heading.tr ? heading.tr.t(heading.titleKey) : heading.titleKey
            font.family: heading.style ? heading.style.fontFamily : "Noto Sans"
            font.pixelSize: heading.style ? heading.style.pageTitleFontSize : 20
            font.weight: Font.Medium
            color: heading.style ? heading.style.onSurface : "#e6e0e9"
            elide: Text.ElideRight
        }

        Label {
            visible: heading.hint !== ""
            width: parent.width
            text: heading.hint
            font.family: heading.style ? heading.style.fontFamily : "Noto Sans"
            font.pixelSize: 12
            color: heading.style ? heading.style.onSurfaceVariant : "#cac4cf"
            elide: Text.ElideRight
        }
    }
}
