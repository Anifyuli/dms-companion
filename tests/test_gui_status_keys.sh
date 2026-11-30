#!/bin/sh
# Every ActionRow statusKey must match a key emitted by CompanionBridge's
# status script. A mismatch renders the daemon pill as Unknown.
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
units=$(grep -oE 'dms-companion-[a-z-]+\.service' "$root/gui/companionbridge.cpp" |
    sed 's/\.service$//; s/^dms-companion-//' | sort -u)
keys=$(grep -oE 'statusKey: "[^"]+"' "$root/gui/qml/ActionsPage.qml" |
    sed 's/statusKey: "//; s/"$//')

for key in $keys; do
    if ! printf '%s\n' "$units" | grep -qx "$key"; then
        printf 'statusKey %s has no matching daemon status key\n' "$key" >&2
        printf 'available keys: %s\n' "$units" >&2
        exit 1
    fi
done

printf 'gui status keys test: OK\n'
