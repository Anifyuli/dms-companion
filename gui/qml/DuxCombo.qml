import QtQuick 2.15
import QtQuick.Controls 2.15

ComboBox {
    id: combo

    property var style

    implicitHeight: combo.style ? combo.style.searchHeight : 48
    font.family: combo.style ? combo.style.fontFamily : "Noto Sans"
    font.pixelSize: 14

    background: Rectangle {
        radius: combo.style ? combo.style.radiusM : 12
        color: combo.style ? combo.style.controlColor : "#2b292f"
        border.width: combo.activeFocus && combo.style ? 2 : 0
        border.color: combo.style ? combo.style.focusColor : "transparent"
    }

    contentItem: TextField {
        anchors.fill: parent
        anchors.rightMargin: 32
        leftPadding: 16
        rightPadding: 0
        topPadding: 8
        bottomPadding: 8
        readOnly: !combo.editable
        text: combo.editText
        font.family: combo.style ? combo.style.fontFamily : "Noto Sans"
        font.pixelSize: 14
        color: combo.style ? combo.style.onSurface : "#e6e0e9"
        background: null
        onEditingFinished: {
            if (combo.editable) {
                combo.editText = text
                combo.currentIndex = combo.find(text)
            }
        }
    }

    DuxIcon {
        z: 2
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.verticalCenter: parent.verticalCenter
        name: "down"
        size: 20
        color: combo.style ? combo.style.alpha(combo.style.onSurfaceVariant, 0.9) : "#cac4cf"
    }

    popup: Popup {
        y: combo.height + 4
        width: combo.width
        padding: 4

        contentItem: ListView {
            id: list
            model: combo.model
            currentIndex: combo.currentIndex
            implicitHeight: Math.min(contentHeight, 280)
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            delegate: ItemDelegate {
                width: list.width
                highlighted: list.isCurrentItem

                background: Rectangle {
                    radius: combo.style ? combo.style.radiusXS : 4
                    color: parent.highlighted && combo.style
                           ? combo.style.selectedContainer
                           : "transparent"
                }

                contentItem: Text {
                    text: modelData
                    font.family: combo.style ? combo.style.fontFamily : "Noto Sans"
                    font.pixelSize: 14
                    color: combo.style ? combo.style.onSurface : "#e6e0e9"
                    elide: Text.ElideRight
                    verticalAlignment: Text.AlignVCenter
                }

                onClicked: {
                    combo.currentIndex = index
                    if (combo.editable)
                        combo.editText = modelData
                    combo.popup.close()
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
