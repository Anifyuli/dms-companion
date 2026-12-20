import QtQuick
import QtQuick.Controls

// Local combo implementation: the platform ComboBox contentItem consumes the
// pointer events that should open the popup, especially in editable mode.
// This keeps one explicit open path and explicit text colors for both modes.
Item {
    id: combo

    property var style
    property var model: []
    property var icons: []
    property int currentIndex: -1
    property bool editable: false
    property string editText: ""
    // Show only the first word of the current entry ("EN  English" -> "EN").
    property bool compactDisplay: false
    // Minimum popup width so long entries are not clipped.
    property real popupMinWidth: 0

    readonly property bool hasIcon: icons.length > 0 &&
                                   currentIndex >= 0 && currentIndex < icons.length

    readonly property string displayText: {
        const text = currentIndex >= 0 && currentIndex < model.length
                     ? String(model[currentIndex]) : editText
        return combo.compactDisplay ? text.split(/\s+/)[0] : text
    }

    signal activated(int index)

    function find(value) {
        for (var i = 0; i < model.length; ++i) {
            if (String(model[i]) === String(value)) {
                return i
            }
        }
        return -1
    }

    function openPopup() {
        if (!combo.enabled) {
            return
        }
        combo.forceActiveFocus()
        if (combo.editable) {
            const selected = combo.find(combo.editText)
            if (selected >= 0) {
                list.currentIndex = selected
            }
        }
        popup.open()
    }

    onCurrentIndexChanged: {
        if (currentIndex >= 0 && currentIndex < model.length) {
            combo.editText = String(model[currentIndex])
        }
    }

    implicitWidth: 220
    implicitHeight: combo.style ? combo.style.searchHeight : 48

    Rectangle {
        anchors.fill: parent
        radius: combo.style ? combo.style.radiusM : 12
        color: combo.style ? combo.style.controlColor : "#2b292f"
        border.width: combo.activeFocus || (editable && input.activeFocus) || popup.opened
                      ? 2 : 0
        border.color: combo.style ? combo.style.focusColor : "#6750a4"
    }

    Image {
        visible: combo.hasIcon
        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        width: 24
        height: 16
        source: combo.hasIcon ? combo.icons[combo.currentIndex] : ""
        fillMode: Image.PreserveAspectFit
        smooth: true
    }

    Label {
        visible: !combo.editable
        anchors.fill: parent
        anchors.rightMargin: 36
        leftPadding: combo.hasIcon ? 44 : 16
        text: combo.displayText
        font.family: combo.style ? combo.style.fontFamily : ""
        font.pixelSize: 14
        color: combo.style ? combo.style.onSurface : "#e6e0e9"
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
    }

    TextField {
        id: input
        visible: combo.editable
        anchors.fill: parent
        anchors.rightMargin: 36
        leftPadding: 16
        rightPadding: 0
        topPadding: 0
        bottomPadding: 0
        text: combo.editText
        font.family: combo.style ? combo.style.fontFamily : ""
        font.pixelSize: 14
        color: combo.style ? combo.style.onSurface : "#e6e0e9"
        selectedTextColor: combo.style ? combo.style.primaryText : "#ffffff"
        selectionColor: combo.style
                        ? combo.style.alpha(combo.style.primary, 0.32) : "#777777"
        background: null
        onTextChanged: {
            if (combo.editable && text !== combo.editText) {
                combo.editText = text
            }
        }
        onEditingFinished: {
            const selected = combo.find(combo.editText)
            if (selected >= 0) {
                combo.currentIndex = selected
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: !combo.editable
        cursorShape: Qt.PointingHandCursor
        onClicked: combo.openPopup()
    }

    DuxIcon {
        z: 2
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        name: "down"
        size: 20
        color: combo.style ? combo.style.alpha(combo.style.onSurfaceVariant, 0.9) : "#cac4cf"

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: combo.openPopup()
        }
    }

    Popup {
        id: popup
        y: combo.height + 4
        // Never narrower than the entries; right aligned if wider than the combo.
        width: Math.max(combo.width, combo.compactDisplay ? 190 : 0,
                        combo.popupMinWidth)
        x: Math.min(0, combo.width - popup.width)
        height: Math.min(Math.max(list.contentHeight, combo.style ? combo.style.searchHeight : 48)
                         + popup.padding * 2, 288)
        padding: 4
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        ListView {
            id: list
            anchors.fill: parent
            model: combo.model
            currentIndex: combo.currentIndex
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            delegate: ItemDelegate {
                width: list.width
                implicitHeight: 36
                padding: 0
                highlighted: ListView.isCurrentItem

                background: Rectangle {
                    radius: combo.style ? combo.style.radiusXS : 4
                    color: parent.highlighted && combo.style
                           ? combo.style.selectedPill
                           : "transparent"
                }

                contentItem: Item {
                    Image {
                        id: entryIcon
                        visible: index >= 0 && index < combo.icons.length
                        anchors.left: parent.left
                        anchors.leftMargin: 10
                        anchors.verticalCenter: parent.verticalCenter
                        width: 24
                        height: 16
                        source: index >= 0 && index < combo.icons.length
                                ? combo.icons[index] : ""
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }

                    Text {
                        anchors.left: entryIcon.visible ? entryIcon.right : parent.left
                        anchors.leftMargin: entryIcon.visible ? 8 : 12
                        anchors.right: parent.right
                        anchors.rightMargin: 12
                        anchors.verticalCenter: parent.verticalCenter
                        text: modelData
                        font.family: combo.style ? combo.style.fontFamily : ""
                        font.pixelSize: 14
                        color: combo.style ? combo.style.onSurface : "#e6e0e9"
                        elide: Text.ElideRight
                    }
                }

                onClicked: {
                    combo.currentIndex = index
                    combo.editText = String(modelData)
                    combo.activated(index)
                    popup.close()
                }
            }
        }

        background: Rectangle {
            radius: combo.style ? combo.style.radiusM : 12
            color: combo.style ? combo.style.paneColor : "#1b191e"
            border.width: 1
            border.color: combo.style ? combo.style.dividerColor : "transparent"
        }
    }
}
