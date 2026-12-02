#!/bin/sh
# GUI form contracts: page-owned titles, key recorders, custom combos, overview
# navigation, and the live status values shown on the overview page.
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)

if grep -q 'TimeoutPage' "$root/gui/qml/Main.qml" "$root/gui/qml/NavSidebar.qml" \
         "$root/gui/qml.qrc" "$root/Makefile"; then
    echo 'timeout still wired as a separate page' >&2
    exit 1
fi

grep -q 'DuxKeyCapture' "$root/gui/qml/InputsPage.qml"
grep -q 'DuxKeyCapture' "$root/gui/qml/ShortcutsPage.qml"
grep -q 'allowClear: true' "$root/gui/qml/ShortcutsPage.qml"
grep -q 'onCleared: companion.clearGuiShortcut' "$root/gui/qml/ShortcutsPage.qml"
grep -q 'bool CompanionBridge::clearGuiShortcut' "$root/gui/companionbridge.cpp"
grep -q 'tr.t("add")' "$root/gui/qml/DuxKeyCapture.qml"
grep -q 'tr.t("remove")' "$root/gui/qml/DuxKeyCapture.qml"
grep -q 'readonly property bool empty' "$root/gui/qml/DuxKeyCapture.qml"
grep -q 'activeFocusOnTab: true' "$root/gui/qml/DuxKeyCapture.qml"
grep -q 'anchors.centerIn: parent' "$root/gui/qml/DuxKeyCapture.qml"
grep -q 'variant: "filled"' "$root/gui/qml/DuxKeyCapture.qml"
grep -q 'visible: !capture.recording && capture.empty' "$root/gui/qml/DuxKeyCapture.qml"
grep -q 'text: capture.tr ? "+\\u00a0"' "$root/gui/qml/DuxKeyCapture.qml"
if grep -q 'DuxField' "$root/gui/qml/ShortcutsPage.qml"; then
    echo 'DMS shortcuts still use a text field' >&2
    exit 1
fi

if grep -q '^ComboBox' "$root/gui/qml/DuxCombo.qml"; then
    echo 'combo delegates popup events to the platform ComboBox' >&2
    exit 1
fi
grep -q 'signal activated' "$root/gui/qml/DuxCombo.qml"
grep -q 'Popup {' "$root/gui/qml/DuxCombo.qml"
grep -q 'TextField {' "$root/gui/qml/DuxCombo.qml"
grep -q 'selectedTextColor' "$root/gui/qml/DuxCombo.qml"
grep -q 'onClicked: combo.openPopup()' "$root/gui/qml/DuxCombo.qml"
grep -q 'height: Math.min(Math.max(list.contentHeight' "$root/gui/qml/DuxCombo.qml"
grep -q 'anchors.fill: parent' "$root/gui/qml/DuxCombo.qml"

grep -q 'DuxNumberStepper' "$root/gui/qml/InputsPage.qml"
grep -q 'setNiriCooldown' "$root/gui/qml/InputsPage.qml"
grep -q 'bool CompanionBridge::setNiriCooldown' "$root/gui/companionbridge.cpp"
if grep -q 'prefix = QStringLiteral("cooldown-ms=%1")' "$root/gui/companionbridge.cpp"; then
    echo 'cooldown token placed before the key combination' >&2
    exit 1
fi
grep -q 'combo + QStringLiteral(" cooldown-ms=%1")' "$root/gui/companionbridge.cpp"

grep -q 'PageTitle' "$root/gui/qml/OverviewPage.qml"
grep -q 'function capitalizeWords' "$root/gui/qml/ValueLabel.qml"
grep -q 'rawText:' "$root/gui/qml/OverviewPage.qml"
grep -q 'signal clicked()' "$root/gui/qml/SettingRow.qml"
grep -q 'onClicked: row.clicked()' "$root/gui/qml/SettingRow.qml"
grep -q 'signal pageRequested' "$root/gui/qml/OverviewPage.qml"
grep -q 'onPageRequested' "$root/gui/qml/Main.qml"
grep -q 'title: page.tr.t("systemTheme")' "$root/gui/qml/OverviewPage.qml"
grep -q 'openDmsSettingsWith("personalization")' "$root/gui/qml/OverviewPage.qml"
grep -q 'function dmsVersionText' "$root/gui/qml/OverviewPage.qml"
grep -q 'glyphName: "version"' "$root/gui/qml/OverviewPage.qml"
grep -q 'case "version"' "$root/gui/qml/DuxIcon.qml"
grep -q 'icons/version.svg' "$root/gui/qml.qrc"
grep -q 'openDmsSettingsWith("about")' "$root/gui/qml/OverviewPage.qml"
grep -q 'title: page.tr.t("loTheme")' "$root/gui/qml/OverviewPage.qml"
grep -q 'function loThemeText' "$root/gui/qml/OverviewPage.qml"
grep -q 'companion.libreOfficeFamily' "$root/gui/qml/OverviewPage.qml"
if grep -q 'compositorText\|tr.t("compositor")\|tr.t("dmsTheme")' \
         "$root/gui/qml/OverviewPage.qml"; then
    echo 'removed overview rows are still present' >&2
    exit 1
fi
grep -q 'dms.version' "$root/gui/companionbridge.cpp"
if grep -q 'compositor.name\|compositor.version' "$root/gui/companionbridge.cpp"; then
    echo 'removed compositor status is still collected' >&2
    exit 1
fi
grep -q 'org.freedesktop.DBus.Properties.Get' "$root/gui/companionbridge.cpp"

# Bluetooth row must show live adapter power, not the daemon's active state.
grep -q 'valueKey: "bluetooth.power"' "$root/gui/qml/ActionsPage.qml"
grep -q 'companion.status\[action.valueKey\]' "$root/gui/qml/ActionRow.qml"
grep -q 'value === "true"' "$root/gui/qml/ActionRow.qml"
grep -q 'value === "false"' "$root/gui/qml/ActionRow.qml"

# Toggle tries BlueZ first, verifies real adapter power, persists only that
# verified value, and escalates to pkexec only after a real rfkill soft block.
grep -q 'static bool bt_soft_blocked' "$root/src/main.c"
grep -q 'static bool bt_power_to' "$root/src/main.c"
grep -q 'static bool bt_unblock_and_wait' "$root/src/main.c"
grep -q 'strcmp(desired, "true") == 0 && bt_soft_blocked()' "$root/src/main.c"
grep -q 'bt_set_powered(adapter, desired)' "$root/src/main.c"
grep -q 'strcmp(actual, desired) == 0' "$root/src/main.c"
grep -q 'write_state(path, actual)' "$root/src/main.c"

grep -q 'onClicked: companion.openDmsSettings()' "$root/gui/qml/NavSidebar.qml"
grep -q 'bool CompanionBridge::openDmsSettings' "$root/gui/companionbridge.cpp"
grep -q 'bool CompanionBridge::openDmsSettingsWith' "$root/gui/companionbridge.cpp"
grep -q 'QStringLiteral("focusOrToggle")' "$root/gui/companionbridge.cpp"
grep -q 'QStringLiteral("focusOrToggleWith")' "$root/gui/companionbridge.cpp"

grep -q 'width: 32' "$root/gui/qml/DuxWindowButton.qml"
grep -q 'radius: 16' "$root/gui/qml/DuxWindowButton.qml"
grep -q 'padding: 0' "$root/gui/qml/DuxWindowButton.qml"
grep -q 'size: 20' "$root/gui/qml/DuxWindowButton.qml"
grep -q 'contentItem: Item {' "$root/gui/qml/DuxWindowButton.qml"
if grep -q 'contentItem: DuxIcon' "$root/gui/qml/DuxWindowButton.qml"; then
    echo 'window glyph is stretched by Button contentItem sizing' >&2
    exit 1
fi
grep -q 'property bool muted' "$root/gui/qml/DuxWindowButton.qml"
grep -q 'muted: true' "$root/gui/qml/Main.qml"
if grep -q 'emphasized' "$root/gui/qml/DuxWindowButton.qml" \
              "$root/gui/qml/Main.qml"; then
    echo 'close button still uses the theme accent' >&2
    exit 1
fi
if grep -q 'minimize' "$root/gui/qml.qrc" "$root/gui/qml/DuxIcon.qml" \
              "$root/gui/qml/Main.qml" "$root/gui/qml/Strings.qml"; then
    echo 'Dux window controls have no minimize button' >&2
    exit 1
fi
grep -q 'Window.Windowed' "$root/gui/qml/DuxWindowControls.qml"
if grep -q 'Window.Normal' "$root/gui/qml/DuxWindowControls.qml"; then
    echo 'QML Window.Normal is not a valid visibility value' >&2
    exit 1
fi

if grep -qi 'creditsdialog\|navabout\|hintcredits\|credits' \
          "$root/gui/qml/Strings.qml" "$root/gui/qml/Main.qml" \
          "$root/gui/qml.qrc"; then
    echo 'removed application info dialog is still wired' >&2
    exit 1
fi

grep -q 'DuxSwitch' "$root/gui/qml/LibreOfficePage.qml"
grep -q 'dms-companion-libreoffice-icons.service' "$root/gui/qml/LibreOfficePage.qml"

if grep -q 'splashInfo\|splash timeout\|splashTimeout' "$root/gui/qml/InputsPage.qml"; then
    echo 'splash data leaked into the inputs page' >&2
    exit 1
fi
if grep -q 'splash timeout' "$root/src/main.c" "$root/README.md" "$root/man/dms-companion.1"; then
    echo 'splash timeout CLI still exposed' >&2
    exit 1
fi

echo 'gui forms test: OK'
