import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

// Numeric input with separate + / - controls, visually distinct from the
// keybind recorder. The value is always an integer inside [minimum, maximum].
Item {
    id: stepper

    property var style
    property int value: 0
    property int minimum: 0
    property int maximum: 600000
    property int step: 1000
    property string suffix: ""

    signal requested(int nextValue)

    Layout.preferredWidth: 260
    Layout.preferredHeight: stepper.style ? stepper.style.buttonHeight : 40
    implicitWidth: 260
    implicitHeight: stepper.style ? stepper.style.buttonHeight : 40

    function clamp(next) {
        return Math.max(stepper.minimum, Math.min(stepper.maximum, next))
    }

    RowLayout {
        anchors.fill: parent
        spacing: stepper.style ? stepper.style.spacingXS : 2

        Rectangle {
            Layout.preferredWidth: stepper.style ? stepper.style.buttonHeight : 40
            Layout.fillHeight: true
            radius: stepper.style ? stepper.style.radiusS : 8
            color: stepper.style ? stepper.style.primary : "#6750a4"
            border.width: stepper.style ? 1 : 0
            border.color: stepper.style ? stepper.style.primary : "#6750a4"
            opacity: minusArea.enabled ? (minusArea.pressed ? 0.75 : 1) : 0.45

            Label {
                anchors.centerIn: parent
                text: "\u2212"
                font.family: stepper.style ? stepper.style.fontFamily : "Noto Sans"
                font.pixelSize: 22
                font.weight: Font.Bold
                color: stepper.style ? stepper.style.primaryText : "#ffffff"
            }

            MouseArea {
                id: minusArea
                anchors.fill: parent
                enabled: !companion.busy && stepper.value > stepper.minimum
                onClicked: stepper.requested(stepper.clamp(stepper.value - stepper.step))
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: stepper.style ? stepper.style.radiusS : 8
            color: stepper.style ? stepper.style.controlNestedColor : "#2b292f"

            Label {
                anchors.centerIn: parent
                text: stepper.value + stepper.suffix
                font.family: stepper.style ? stepper.style.monoFontFamily : "monospace"
                font.pixelSize: 14
                color: stepper.style ? stepper.style.onSurface : "#e6e0e9"
            }
        }

        Rectangle {
            Layout.preferredWidth: stepper.style ? stepper.style.buttonHeight : 40
            Layout.fillHeight: true
            radius: stepper.style ? stepper.style.radiusS : 8
            color: stepper.style ? stepper.style.primary : "#6750a4"
            border.width: stepper.style ? 1 : 0
            border.color: stepper.style ? stepper.style.primary : "#6750a4"
            opacity: plusArea.enabled ? (plusArea.pressed ? 0.75 : 1) : 0.45

            Label {
                anchors.centerIn: parent
                text: "+"
                font.family: stepper.style ? stepper.style.fontFamily : "Noto Sans"
                font.pixelSize: 22
                font.weight: Font.Bold
                color: stepper.style ? stepper.style.primaryText : "#ffffff"
            }

            MouseArea {
                id: plusArea
                anchors.fill: parent
                enabled: !companion.busy && stepper.value < stepper.maximum
                onClicked: stepper.requested(stepper.clamp(stepper.value + stepper.step))
            }
        }
    }
}
