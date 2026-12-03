import QtQuick
import QtQuick.Layouts

// Action buttons at the bottom of a page. Right aligned like before, but the
// buttons wrap onto a second line when the window is too narrow instead of
// running past the edge or having their labels elided.
//
// Flow runs right-to-left, so declare the primary action first:
//
//     ButtonBar { DuxButton { /* Save */ } DuxButton { /* secondary */ } }
Item {
    id: bar

    property real spacing: 8
    default property alias content: flow.data

    Layout.fillWidth: true
    implicitHeight: flow.implicitHeight

    Flow {
        id: flow
        width: bar.width
        spacing: bar.spacing
        layoutDirection: Qt.RightToLeft
    }
}
