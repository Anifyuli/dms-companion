#!/bin/sh
# shell overlay apply/status/restore must stay headless.
set -eu

bin=$1
repo=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/bin" "$tmp/upstream/Modules/DBar" "$tmp/upstream/Common" \
         "$tmp/upstream/Assets" "$tmp/data/shell" "$tmp/xdg" "$tmp/config" "$tmp/home"

cat >"$tmp/bin/systemctl" <<EOF
#!/bin/sh
printf '%s\n' "\$*" >>"$tmp/systemctl.log"
if [ "\$1" = "--user" ] && [ "\$2" = "show" ]; then
    printf 'Environment=DMS_SHELL_DIR=%s/dms-shell/companion\n' "$tmp/xdg"
fi
exit 0
EOF
chmod +x "$tmp/bin/systemctl"

printf 'original bar body\n' >"$tmp/upstream/Modules/DBar/DBarBody.qml"
printf 'original keyutils\n' >"$tmp/upstream/Common/KeyUtils.js"
printf 'plain asset\n' >"$tmp/upstream/Assets/wallpaper.png"

# Build patches the same way the bundled ones are shaped (a/ b/ labels).
mkdir -p "$tmp/patched/Modules/DBar" "$tmp/patched/Common"
printf 'original bar body\npatched reveal block\n' >"$tmp/patched/Modules/DBar/DBarBody.qml"
printf 'original keyutils\npatched keycap block\n' >"$tmp/patched/Common/KeyUtils.js"
diff -u --label a/Modules/DBar/DBarBody.qml --label b/Modules/DBar/DBarBody.qml \
    "$tmp/upstream/Modules/DBar/DBarBody.qml" \
    "$tmp/patched/Modules/DBar/DBarBody.qml" >"$tmp/data/shell/dbar-body.patch" || true
diff -u --label a/Common/KeyUtils.js --label b/Common/KeyUtils.js \
    "$tmp/upstream/Common/KeyUtils.js" \
    "$tmp/patched/Common/KeyUtils.js" >"$tmp/data/shell/keyutils.patch" || true

run_shell() {
    PATH="$tmp/bin:$PATH" HOME="$tmp/home" \
        XDG_DATA_HOME="$tmp/xdg" XDG_CONFIG_HOME="$tmp/config" \
        DMS_COMPANION_DATA_DIR="$tmp/data" DMS_UPSTREAM_DIR="$tmp/upstream" \
        "$bin" shell "$@"
}

overlay="$tmp/xdg/dms-shell/companion"

"$bin" --help >"$tmp/help"
grep -q 'shell status' "$tmp/help"
grep -q 'shell apply' "$tmp/help"
grep -q 'shell restore' "$tmp/help"

run_shell status >"$tmp/out"
grep -q "^dms.shell.upstream=$tmp/upstream$" "$tmp/out"
grep -q '^dms.shell.upstream.present=true$' "$tmp/out"
grep -q '^dms.shell.overlay.present=false$' "$tmp/out"
grep -q '^dms.shell.dbar-body=missing$' "$tmp/out"
grep -q '^dms.shell.keyutils=missing$' "$tmp/out"
grep -q '^dms.shell.env=companion$' "$tmp/out"

# DMS 2.2-style upstream: no shell.qml => apply must refuse to write drop-in
run_shell apply >"$tmp/apply.out" 2>&1 && {
    echo 'shell apply should fail when upstream has no shell.qml' >&2
    exit 1
}
grep -q 'no shell.qml' "$tmp/apply.out"
[ ! -f "$tmp/config/systemd/user/dms.service.d/dms-companion-shell.conf" ]

# Legacy/file-based upstream: has shell.qml => apply works and writes drop-in
printf 'qml shell
' >"$tmp/upstream/shell.qml"
run_shell apply >"$tmp/apply2.out"
grep -q 'dbar-body applied' "$tmp/apply2.out"
grep -q 'keyutils applied' "$tmp/apply2.out"
grep -q 'try-restart' "$tmp/apply2.out"
grep -q 'patched reveal block' "$overlay/Modules/DBar/DBarBody.qml"
grep -q 'patched keycap block' "$overlay/Common/KeyUtils.js"
[ -L "$overlay/Assets" ]
[ -L "$overlay/Modules/DBar/DBarBody.qml" ] && { echo 'patched file stayed a symlink' >&2; exit 1; }
[ -f "$overlay/Modules/AppMissing.qml" ] && { echo 'unexpected file' >&2; exit 1; }
[ -f "$tmp/config/systemd/user/dms.service.d/dms-companion-shell.conf" ]
grep -q 'daemon-reload' "$tmp/systemctl.log"
grep -q 'try-restart dms.service' "$tmp/systemctl.log"

# Sibling entries inside real dirs must be mirrored as symlinks.
mkdir -p "$tmp/upstream/Modules/Other"
printf 'sibling\n' >"$tmp/upstream/Modules/Other/Widget.qml"
run_shell apply >/dev/null
[ -L "$overlay/Modules/Other" ] || [ -L "$overlay/Modules/Other/Widget.qml" ]

run_shell status >"$tmp/out2"
grep -q '^dms.shell.dbar-body=patched$' "$tmp/out2"
grep -q '^dms.shell.keyutils=patched$' "$tmp/out2"

run_shell restore >"$tmp/restore.out"
grep -q 'reverted' "$tmp/restore.out"
[ -L "$overlay/Modules/DBar/DBarBody.qml" ]
[ -L "$overlay/Common/KeyUtils.js" ]
run_shell status >"$tmp/out3"
grep -q '^dms.shell.dbar-body=stock$' "$tmp/out3"
grep -q '^dms.shell.keyutils=stock$' "$tmp/out3"

# Re-apply must be idempotent.
run_shell apply >/dev/null
grep -q 'patched reveal block' "$overlay/Modules/DBar/DBarBody.qml"

# Missing upstream must fail cleanly.
DMS_COMPANION_DATA_DIR="$tmp/data" DMS_UPSTREAM_DIR="$tmp/nope" \
    XDG_DATA_HOME="$tmp/xdg" XDG_CONFIG_HOME="$tmp/config" HOME="$tmp/home" \
    PATH="$tmp/bin:$PATH" "$bin" shell apply >"$tmp/fail.out" 2>&1 && {
    echo 'shell apply succeeded without upstream' >&2
    exit 1
}
grep -q 'DMS shell not found' "$tmp/fail.out"

printf '%s\n' 'shell cli test: OK'
