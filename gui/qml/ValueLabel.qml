import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

// One trailing-value treatment for Overview rows. Values are Title Cased
// without flattening existing acronyms such as DMS or hex colors.
Label {
    id: value

    property var style
    property string rawText: ""

    function capitalizeWords(text) {
        return String(text || "").replace(/(^|[\s\u00b7\-])([a-z])/g,
            function(match, separator, letter, offset, full) {
                if (letter === "v" && /^\d/.test(full.charAt(offset + match.length))) {
                    return match
                }
                return separator + letter.toUpperCase()
            })
    }

    Layout.alignment: Qt.AlignVCenter
    Layout.maximumWidth: 360
    text: value.capitalizeWords(value.rawText)
    font.family: style ? style.fontFamily : "Noto Sans"
    font.pixelSize: 13
    color: style ? style.onSurfaceVariant : "#777777"
    elide: Text.ElideRight
    horizontalAlignment: Text.AlignRight
}
