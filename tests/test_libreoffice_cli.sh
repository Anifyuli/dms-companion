#!/bin/sh
# Integration smoke test: LibreOffice icon style follows DMS mode and config.
set -eu

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/bin" "$tmp/home/.config/dms-companion" \
    "$tmp/home/.config/libreoffice/4/user" "$tmp/state"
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
    printf '%s\n' light >"$DMS_TEST_MODE_FILE"
    cat "$DMS_TEST_SIGNALS"
fi
EOF
chmod +x "$tmp/bin/dms" "$tmp/bin/soffice" "$tmp/bin/gdbus"

xcu="$tmp/home/.config/libreoffice/4/user/registrymodifications.xcu"
cat >"$xcu" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<oor:items xmlns:oor="http://openoffice.org/2001/registry">
<item oor:path="/org.openoffice.Office.Common/Misc"><prop oor:name="FirstRun" oor:op="fuse"><value>false</value></prop></item>
</oor:items>
EOF

cat >"$tmp/signals" <<'EOF'
org.freedesktop.portal.Desktop.SettingChanged 'org.gnome.desktop.interface', 'color-scheme', <'prefer-light'>
EOF

export HOME="$tmp/home"
export XDG_STATE_HOME="$tmp/state"
export PATH="$tmp/bin:$PATH"
export DMS_TEST_MODE_FILE="$tmp/mode"
export DMS_TEST_SIGNALS="$tmp/signals"

"$bin" libreoffice-icons apply
grep -q '<value>papirus_dark</value>' "$xcu"
if grep -q '</item><prop' "$xcu"; then
    printf '%s\n' 'SymbolStyle must stay inside the Misc item' >&2
    exit 1
fi

printf '%s\n' light >"$tmp/mode"
"$bin" libreoffice-icons apply
grep -q '<value>papirus</value>' "$xcu"

printf '%s\n' 'family=colibre' >"$config"
printf '%s\n' dark >"$tmp/mode"
"$bin" libreoffice-icons apply
grep -q '<value>colibre_dark</value>' "$xcu"
printf '%s\n' light >"$tmp/mode"
"$bin" libreoffice-icons apply
grep -q '<value>colibre</value>' "$xcu"

printf '%s\n' 'family=bogus' >"$config"
printf '%s\n' dark >"$tmp/mode"
"$bin" libreoffice-icons apply
grep -q '<value>papirus_dark</value>' "$xcu"

: >"$config"
printf '%s\n' dark >"$tmp/mode"
printf '%s\n' 'dark:papirus_dark' >"$tmp/state/dms-libreoffice-icons"
sed -i 's/<value>papirus_dark<\/value>/<value>colibre<\/value>/' "$xcu"
"$bin" libreoffice-icons daemon
grep -q '<value>papirus</value>' "$xcu"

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
if grep -q 'papirus' "$xcu"; then
    printf '%s\n' 'old SymbolStyle must be replaced in its own Misc item' >&2
    exit 1
fi
if grep -q '</item><prop' "$xcu"; then
    printf '%s\n' 'SymbolStyle must stay inside the Misc item' >&2
    exit 1
fi

printf '%s\n' 'libreoffice cli test: OK'
