import QtQuick 2.15
import QtQuick.Controls 2.15

ComboBox {
    id: combo

    property var style

    implicitHeight: 40
    font.pixelSize: 14

    background: Rectangle {
        radius: combo.style ? combo.style.radiusM : 12
        color: combo.style ? combo.style.controlColor : "#eeeeee"
        border.width: 1
        border.color: combo.style ? combo.style.borderColor : "transparent"
    }

    contentItem: TextField {
        anchors.fill: parent
        anchors.rightMargin: 28
        leftPadding: 12
        rightPadding: 0
        topPadding: 8
        bottomPadding: 8
        readOnly: !combo.editable
        text: combo.editText
        font.pixelSize: 14
        color: combo.style ? combo.style.onSurface : "#333333"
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
        anchors.rightMargin: 11
        anchors.verticalCenter: parent.verticalCenter
        name: "down"
        size: 14
        color: combo.style ? combo.style.alpha(combo.style.onSurfaceVariant, 0.85) : "#888888"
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
                           ? combo.style.alpha(combo.style.primary, combo.style.isLight ? 0.14 : 0.22)
                           : "transparent"
                }

                contentItem: Text {
                    text: modelData
                    font.pixelSize: 13
                    color: combo.style ? combo.style.onSurface : "#333333"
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
            color: combo.style ? combo.style.paneColor : "#ffffff"
            border.width: 1
            border.color: combo.style ? combo.style.borderColor : "transparent"
        }
    }
}
