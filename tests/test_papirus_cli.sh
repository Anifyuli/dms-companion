#!/bin/sh
# papirus-icons apply must rebuild folder themes from the DMS palette.
set -eu

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

home=$tmp/home
source_root=$tmp/source
state=$tmp/state
mkdir -p "$home/.local/share/color-schemes" "$state"

palette() {
    mode=$1
    body=$2
    edge=$3
    glyph=$4
    cat >"$home/.local/share/color-schemes/DankMatugen$mode.colors" <<EOF
[Colors:Selection]
BackgroundNormal=$body
BackgroundAlternate=$edge
ForegroundNormal=$glyph
EOF
}

palette Dark 125,174,163 53,90,88 27,27,27
palette Light 69,112,122 79,127,141 242,229,188

for mode in Dark Light; do
    places="$source_root/Papirus-$mode/48x48/places"
    apps="$source_root/Papirus-$mode/48x48/apps"
    mkdir -p "$places" "$apps"
    printf '%s\n' '<svg><path fill="#08382e"/><path fill="#12806a"/><path fill="#16a085"/></svg>' \
        >"$places/folder-blue.svg"
    printf '%s\n' '<svg><path fill="#12806a"/><path fill="#16a085"/><path fill="#08382e"/></svg>' \
        >"$places/folder-teal.svg"
    ln -s folder-blue.svg "$places/folder.svg"
    printf '%s\n' '<svg><path fill="#ff0000"/></svg>' >"$places/folder-red.svg"
    printf '%s\n' '<svg><path fill="#bbbbbb"/></svg>' >"$places/user-trash.svg"
    printf '%s\n' '<svg><path fill="#cccccc"/></svg>' >"$places/user-trash-full.svg"
    printf '%s\n' '<svg id="kitty"/>' >"$apps/kitty.svg"
done

"$bin" --help >"$tmp/help"
grep -q 'papirus-icons apply' "$tmp/help"
grep -q 'papirus-icons daemon' "$tmp/help"

HOME="$home" XDG_STATE_HOME="$state" DMS_PAPIRUS_SOURCE_ROOT="$source_root" \
    "$bin" papirus-icons apply >"$tmp/out"
grep -q 'Papirus-Dark-DMS' "$tmp/out"
grep -q 'Papirus-Light-DMS' "$tmp/out"

dark="$home/.local/share/icons/Papirus-Dark-DMS"
light="$home/.local/share/icons/Papirus-Light-DMS"
dark_places="$dark/48x48/places"

[ -f "$dark_places/folder.svg" ]
# Non-folder-variant places icons must be kept (recolored), e.g. the trash
# icons the dock resolves through the theme — skipping them made lookups fall
# back and stall after login.
[ -f "$dark_places/folder-red.svg" ]
[ -f "$dark_places/user-trash.svg" ]
[ -f "$dark_places/user-trash-full.svg" ]
[ -f "$light/48x48/places/user-trash.svg" ]
grep -q '#7daea3' "$dark_places/folder.svg"
grep -q '#355a58' "$dark_places/folder.svg"
grep -q '#1b1b1b' "$dark_places/folder.svg"
! grep -q '#16a085' "$dark_places/folder.svg"
! grep -q '#12806a' "$dark_places/folder.svg"
! grep -q '#08382e' "$dark_places/folder.svg"

grep -q '#4f7f8d' "$light/48x48/places/folder.svg"
grep -q '#45707a' "$light/48x48/places/folder.svg"
grep -q '#f2e5bc' "$light/48x48/places/folder.svg"

grep -q 'Inherits=Papirus-Dark,hicolor' "$dark/index.theme"
for size in 16 22 24 32 48 64 96; do
    [ -f "$dark/${size}x${size}/places/folder.svg" ]
done
[ -e "$dark/48x48/apps/kitty.svg" ]
[ -e "$light/48x48/apps/kitty.svg" ]
[ -f "$state/dms-papirus-icons" ]

# A palette edit must change the generated colors, not only the cache key.
palette Dark 200,100,50 120,60,30 255,255,255
HOME="$home" XDG_STATE_HOME="$state" DMS_PAPIRUS_SOURCE_ROOT="$source_root" \
    "$bin" papirus-icons apply >"$tmp/out2"
grep -q '#c86432' "$dark_places/folder.svg"
grep -q '#783c1e' "$dark_places/folder.svg"
grep -q '#ffffff' "$dark_places/folder.svg"

# Environment hooks keep packaged and test runs away from the live theme root.
alt=$tmp/alt
HOME="$home" XDG_STATE_HOME="$state" DMS_PAPIRUS_SOURCE_ROOT="$source_root" \
    DMS_PAPIRUS_ICON_ROOT="$alt" DMS_PAPIRUS_SUFFIX=-DMS \
    "$bin" papirus-icons apply >"$tmp/out3"
[ -f "$alt/Papirus-Dark-DMS/index.theme" ]
grep -q 'Inherits=Papirus-Dark,hicolor' "$alt/Papirus-Dark-DMS/index.theme"

printf '%s\n' 'papirus cli test: OK'
