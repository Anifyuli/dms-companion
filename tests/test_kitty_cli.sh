#!/bin/sh
# kitty apply must refresh kitty.conf so Kitty notices DMS color changes.
set -eu

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/kitty"
: >"$tmp/kitty/kitty.conf"
: >"$tmp/kitty/dank-theme.conf"

"$bin" --help >"$tmp/help"
grep -q 'kitty apply' "$tmp/help"
grep -q 'kitty daemon' "$tmp/help"
grep -q 'restart Kitty once' "$tmp/help"

before=$(stat -c %Y "$tmp/kitty/kitty.conf")
sleep 1
XDG_CONFIG_HOME="$tmp" "$bin" kitty apply >"$tmp/out"
grep -q 'Kitty config reload requested' "$tmp/out"
after=$(stat -c %Y "$tmp/kitty/kitty.conf")
[ "$after" -gt "$before" ]

printf '%s\n' 'kitty cli test: OK'
