#!/bin/sh
# Integration smoke test: LibreOffice icon style follows DMS mode and config.
set -eu
set -x

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/bin" "$tmp/home/.config/dms-companion" \
    "$tmp/home/.config/libreoffice/4/user" "$tmp/state" "$tmp/share/config"
for style in papirus papirus_dark colibre colibre_dark sukapura sukapura_dark \
    yaru helpimg; do
    : >"$tmp/share/config/images_$style.zip"
done
config="$tmp/home/.config/dms-companion/libreoffice-icons.conf"
: >"$config"
printf '%s\n' dark >"$tmp/mode"

cat >"$tmp/bin/dms" <<'EOF'
#!/bin/sh
case "$*" in
    "ipc call theme getMode")
        cat "$DMS_TEST_MODE_FILE"
        ;;
    "ipc call settings get iconThemeLight")
        printf '%s\n' Papirus
        ;;
    "ipc call settings get iconThemeDark")
        printf '%s\n' Papirus-Dark
        ;;
esac
EOF
cat >"$tmp/bin/soffice" <<'EOF'
#!/bin/sh
exit 0
EOF
cat >"$tmp/bin/gdbus" <<'EOF'
#!/bin/sh
if [ "$1 $2" = "monitor --session" ]; then
    printf '%s\n' "${DMS_TEST_DAEMON_MODE:-light}" >"$DMS_TEST_MODE_FILE"
    cat "$DMS_TEST_SIGNALS"
fi
EOF
chmod +x "$tmp/bin/dms" "$tmp/bin/soffice" "$tmp/bin/gdbus"

xcu="$tmp/home/.config/libreoffice/4/user/registrymodifications.xcu"
cat >"$xcu" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<oor:items xmlns:oor="http://openoffice.org/2001/registry">
<item oor:path="/org.openoffice.Office.Common/Misc"><prop oor:name="FirstRun" oor:op="fuse"><value>false</value></prop></item>
<item oor:path="/org.openoffice.Office.Common/Appearance"><prop oor:name="ApplicationAppearance" oor:op="fuse"><value>0</value></prop></item>
<item oor:path="/org.openoffice.Office.UI/ColorScheme"><prop oor:name="CurrentColorScheme" oor:op="fuse"><value>COLOR_SCHEME_LIBREOFFICE_AUTOMATIC</value></prop></item>
</oor:items>
EOF

cat >"$tmp/signals" <<'EOF'
org.freedesktop.portal.Desktop.SettingChanged 'org.gnome.desktop.interface', 'color-scheme', <'prefer-light'>
EOF

export HOME="$tmp/home"
export XDG_CONFIG_HOME="$tmp/home/.config"
export XDG_STATE_HOME="$tmp/state"
export PATH="$tmp/bin:$PATH"
export DMS_TEST_MODE_FILE="$tmp/mode"
export DMS_TEST_SIGNALS="$tmp/signals"

assert_color() {
    grep -qF "/$1/$2\"><prop oor:name=\"Color\" oor:op=\"fuse\"><value>$3</value></prop>" "$xcu"
}

assert_mode() {
    grep -qF "<prop oor:name=\"ApplicationAppearance\" oor:op=\"fuse\"><value>$1</value></prop>" "$xcu"
    grep -qF "<prop oor:name=\"CurrentColorScheme\" oor:op=\"fuse\"><value>$2</value></prop>" "$xcu"
}

assert_appearance() {
    assert_mode "$1" "$2"
    grep -qF "<prop oor:name=\"UseOnlyWhiteDocBackground\" oor:op=\"fuse\"><value>true</value></prop>" "$xcu"
    grep -qF "<prop oor:name=\"LibreOfficeTheme\" oor:op=\"fuse\"><value>1</value></prop>" "$xcu"
    grep -qF "/$2/DocColor\"><prop oor:name=\"Color\" oor:op=\"fuse\"><value>16777215</value></prop>" "$xcu"
    grep -qF "<prop oor:name=\"Light\" oor:op=\"fuse\"><value>16777215</value></prop>" "$xcu"
    grep -qF "<prop oor:name=\"Dark\" oor:op=\"fuse\"><value>16777215</value></prop>" "$xcu"
    if [ "$1" = 2 ]; then
        grep -qF "/$2/WindowColor\"><prop oor:name=\"Color\" oor:op=\"fuse\"><value>3289135</value></prop>" "$xcu"
        grep -qF "/$2/BaseColor\"><prop oor:name=\"Color\" oor:op=\"fuse\"><value>1776411</value></prop>" "$xcu"
        grep -qF "/$2/AppBackground\"><prop oor:name=\"Color\" oor:op=\"fuse\"><value>3289135</value></prop>" "$xcu"
        grep -qF "<prop oor:name=\"Dark\" oor:op=\"fuse\"><value>3289135</value></prop>" "$xcu"
    else
        grep -qF "/$2/BaseColor\"><prop oor:name=\"Color\" oor:op=\"fuse\"><value>16777215</value></prop>" "$xcu"
        grep -qF "/$2/AppBackground\"><prop oor:name=\"Color\" oor:op=\"fuse\"><value>16777215</value></prop>" "$xcu"
        grep -qF "/$2/WindowColor\"><prop oor:name=\"Color\" oor:op=\"fuse\"><value>16777215</value></prop>" "$xcu"
        grep -qF "<prop oor:name=\"Light\" oor:op=\"fuse\"><value>16777215</value></prop>" "$xcu"
    fi
}

"$bin" libreoffice-icons list >"$tmp/list"
grep -qx 'sukapura' "$tmp/list"
grep -qx 'sukapura_dark' "$tmp/list"
grep -qx 'yaru' "$tmp/list"
if grep -q 'helpimg' "$tmp/list"; then
    printf '%s\n' 'helper images must not be listed as icon styles' >&2
    exit 1
fi

"$bin" libreoffice-icons apply
grep -q '<value>papirus_dark</value>' "$xcu"
assert_appearance 2 COLOR_SCHEME_LIBREOFFICE_DARK
if grep -q '</item><prop' "$xcu"; then
    printf '%s\n' 'SymbolStyle must stay inside the Misc item' >&2
    exit 1
fi

printf '%s\n' light >"$tmp/mode"
"$bin" libreoffice-icons apply
grep -q '<value>papirus</value>' "$xcu"
assert_appearance 1 COLOR_SCHEME_LIBREOFFICE_LIGHT

printf '%s\n' 'family=colibre' >"$config"
printf '%s\n' dark >"$tmp/mode"
"$bin" libreoffice-icons apply
grep -q '<value>colibre_dark</value>' "$xcu"
assert_appearance 2 COLOR_SCHEME_LIBREOFFICE_DARK
printf '%s\n' light >"$tmp/mode"
"$bin" libreoffice-icons apply
grep -q '<value>colibre</value>' "$xcu"
assert_appearance 1 COLOR_SCHEME_LIBREOFFICE_LIGHT

printf '%s\n' 'family=sukapura' >"$config"
printf '%s\n' dark >"$tmp/mode"
"$bin" libreoffice-icons apply
grep -q '<value>sukapura_dark</value>' "$xcu"

printf '%s\n' 'family=yaru' >"$config"
"$bin" libreoffice-icons apply
grep -q '<value>yaru</value>' "$xcu"

printf '%s\n' 'family=custom-icon' >"$config"
"$bin" libreoffice-icons apply
grep -q '<value>custom-icon</value>' "$xcu"

: >"$config"
printf '%s\n' dark >"$tmp/mode"
printf '%s\n' 'dark:papirus_dark:theme-v5:stale' >"$tmp/state/dms-libreoffice-icons"
sed -i 's/<value>custom-icon<\/value>/<value>colibre<\/value>/' "$xcu"
"$bin" libreoffice-icons daemon
grep -q '<value>papirus</value>' "$xcu"
assert_appearance 1 COLOR_SCHEME_LIBREOFFICE_LIGHT

cat >"$xcu" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<oor:items xmlns:oor="http://openoffice.org/2001/registry">
<item oor:path="/org.openoffice.Office.Common/Misc"><prop oor:name="FirstRun" oor:op="fuse"><value>false</value></prop></item>
<item oor:path="/org.openoffice.Office.Common/Misc"><prop oor:name="SymbolStyle" oor:op="fuse"><value>papirus</value></prop></item>
</oor:items>
EOF
printf '%s\n' 'family=colibre' >"$config"
printf '%s\n' dark >"$tmp/mode"
"$bin" libreoffice-icons apply
grep -q '<value>colibre_dark</value>' "$xcu"
assert_appearance 2 COLOR_SCHEME_LIBREOFFICE_DARK
if grep -q 'papirus' "$xcu"; then
    printf '%s\n' 'old SymbolStyle must be replaced in its own Misc item' >&2
    exit 1
fi
if grep -q '</item><prop' "$xcu"; then
    printf '%s\n' 'SymbolStyle must stay inside the Misc item' >&2
    exit 1
fi

scheme="$tmp/DankMatugen.colors"
cat >"$scheme" <<'EOF'
[Colors:Window]
BackgroundNormal=10,20,30
ForegroundNormal=40,50,60
BackgroundAlternate=7,8,9
[Colors:View]
BackgroundNormal=70,80,90
BackgroundAlternate=13,14,15
ForegroundLink=19,20,21
ForegroundVisited=22,23,24
[Colors:Button]
BackgroundNormal=160,170,180
ForegroundNormal=190,200,210
[Colors:Selection]
BackgroundNormal=220,230,240
ForegroundNormal=250,251,252
[Colors:Header]
BackgroundNormal=1,2,3
ForegroundNormal=4,5,6
BackgroundAlternate=7,8,9
[Colors:Header][Inactive]
BackgroundNormal=43,44,45
ForegroundInactive=46,47,48
BackgroundAlternate=49,50,51
EOF
export DMS_TEST_COLOR_SCHEME="$scheme"
: >"$config"
printf '%s\n' dark >"$tmp/mode"
"$bin" libreoffice-icons apply
assert_mode 2 COLOR_SCHEME_LIBREOFFICE_DARK
assert_color COLOR_SCHEME_LIBREOFFICE_DARK WindowColor 660510
assert_color COLOR_SCHEME_LIBREOFFICE_DARK WindowTextColor 2634300
assert_color COLOR_SCHEME_LIBREOFFICE_DARK BaseColor 4608090
assert_color COLOR_SCHEME_LIBREOFFICE_DARK ButtonColor 10529460
assert_color COLOR_SCHEME_LIBREOFFICE_DARK AccentColor 14477040
assert_color COLOR_SCHEME_LIBREOFFICE_DARK MenuColor 66051
assert_color COLOR_SCHEME_LIBREOFFICE_DARK InactiveColor 2829357
assert_color COLOR_SCHEME_LIBREOFFICE_DARK Links 1250325
assert_color COLOR_SCHEME_LIBREOFFICE_DARK LinksVisited 1447704

printf '%s\n' light >"$tmp/mode"
"$bin" libreoffice-icons apply
assert_mode 1 COLOR_SCHEME_LIBREOFFICE_LIGHT
assert_color COLOR_SCHEME_LIBREOFFICE_LIGHT WindowColor 660510
assert_color COLOR_SCHEME_LIBREOFFICE_LIGHT AccentColor 14477040

cache="$tmp/state/dms-libreoffice-icons"
fp_before=$(sed -n 's/.*theme-v5://p' "$cache")
if [ -z "$fp_before" ]; then
    printf '%s\n' 'cache key must carry palette fingerprint' >&2
    exit 1
fi

sed -i 's/^BackgroundNormal=220,230,240$/BackgroundNormal=220,230,241/' "$scheme"
printf '%s\n' dark >"$tmp/mode"
printf '%s\n' dark >"$tmp/daemon-mode"
cat >"$tmp/signals" <<'EOF'
org.freedesktop.portal.Desktop.SettingChanged 'org.gnome.desktop.interface', 'icon-theme', <'Papirus'>
EOF
export DMS_TEST_DAEMON_MODE=dark
"$bin" libreoffice-icons daemon
assert_color COLOR_SCHEME_LIBREOFFICE_DARK AccentColor 14477041
fp_after=$(sed -n 's/.*theme-v5://p' "$cache")
if [ "$fp_after" = "$fp_before" ]; then
    printf '%s\n' 'palette change must update cache fingerprint' >&2
    exit 1
fi
unset DMS_TEST_COLOR_SCHEME DMS_TEST_DAEMON_MODE

printf '%s\n' 'libreoffice cli test: OK'
