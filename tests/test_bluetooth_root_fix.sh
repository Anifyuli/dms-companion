#!/bin/sh
# Regression: root-fix must not re-enable BlueZ auto power-on.
set -eu

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

cat >"$tmp/pkexec" <<EOF
#!/bin/sh
printf '%s\n' "\$3" >"$tmp/script"
exit 0
EOF
chmod +x "$tmp/pkexec"

PATH="$tmp:$PATH" "$bin" bluetooth root-fix

grep -q 'AutoEnable=false' "$tmp/script"
if grep -q 'AutoEnable=true' "$tmp/script"; then
    printf '%s\n' 'root-fix still enables AutoEnable' >&2
    exit 1
fi
grep -q 'systemctl mask systemd-rfkill.socket systemd-rfkill.service' "$tmp/script"

printf '%s\n' 'bluetooth root-fix test: OK'
