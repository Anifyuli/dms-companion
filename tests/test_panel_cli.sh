#!/bin/sh
# panel config, IPC actions, and validation must stay headless.
set -eu

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/bin" "$tmp/config"
cat >"$tmp/bin/dms" <<EOF
#!/bin/sh
printf '%s\n' "\$*" >>"$tmp/ipc.log"
printf 'visible\n'
EOF
chmod +x "$tmp/bin/dms"

run_panel() {
    PATH="$tmp/bin:$PATH" HOME="$tmp/home" XDG_CONFIG_HOME="$tmp/config" \
        "$bin" panel "$@"
}

"$bin" --help >"$tmp/help"
grep -q 'panel status' "$tmp/help"
grep -q 'panel delay' "$tmp/help"
grep -q 'panel fullscreen' "$tmp/help"
grep -q 'panel reveal-corners' "$tmp/help"
grep -q 'panel reveal-ignore' "$tmp/help"
grep -q 'panel suppress' "$tmp/help"

run_panel status >"$tmp/out"
grep -q '^panel.autohide=true$' "$tmp/out"
grep -q '^panel.fullscreen_only=false$' "$tmp/out"
grep -q '^panel.reveal_delay=150$' "$tmp/out"
grep -q '^dms.bar=visible$' "$tmp/out"
grep -q '^dms.bar.position=' "$tmp/out"
grep -q '^dms.bar.revealCornersOnly=false$' "$tmp/out"
grep -q '^dms.bar.revealCornerSize=160$' "$tmp/out"
grep -q '^dms.bar.revealIgnoreApps=$' "$tmp/out"

run_panel disable >/dev/null
grep -q '^autohide=false$' "$tmp/config/dms-companion/panel.conf"
grep -q 'ipc call bar manualHide index 0' "$tmp/ipc.log"

run_panel delay 300 >/dev/null
grep -q '^reveal_delay=300$' "$tmp/config/dms-companion/panel.conf"

run_panel target id main >/dev/null
grep -q '^selector=id$' "$tmp/config/dms-companion/panel.conf"
grep -q '^value=main$' "$tmp/config/dms-companion/panel.conf"
grep -q 'ipc call bar manualHide id main' "$tmp/ipc.log"

run_panel reload >/dev/null
grep -q 'ipc call bar manualHide id main' "$tmp/ipc.log"

run_panel enable >/dev/null
grep -q 'ipc call bar autoHide id main' "$tmp/ipc.log"

run_panel fullscreen >/dev/null
grep -q '^autohide=false$' "$tmp/config/dms-companion/panel.conf"
grep -q '^fullscreen_only=true$' "$tmp/config/dms-companion/panel.conf"
grep -q 'ipc call bar manualHide id main' "$tmp/ipc.log"

mkdir -p "$tmp/config/dms"
cat >"$tmp/config/dms/settings.json" <<EOF
{"barConfigs":[{"id":"main","name":"Primary"}]}
EOF
run_panel reload >"$tmp/patch"
grep -q 'applied to DMS settings' "$tmp/patch"
jq -e '.barConfigs[0].autoHide == false and .barConfigs[0].autoHideDelay == 300 and .barConfigs[0].hideOnFullscreen == true' \
    "$tmp/config/dms/settings.json" >/dev/null
[ -f "$tmp/config/dms/settings.json.bak" ]

run_panel enable >/dev/null
jq -e '.barConfigs[0].autoHide == true and .barConfigs[0].hideOnFullscreen == true' \
    "$tmp/config/dms/settings.json" >/dev/null

run_panel disable >/dev/null
jq -e '.barConfigs[0].autoHide == false and .barConfigs[0].hideOnFullscreen == false' \
    "$tmp/config/dms/settings.json" >/dev/null

run_panel reveal-corners status >"$tmp/corners"
grep -q '^dms.bar.revealCornersOnly=' "$tmp/corners"
grep -q '^dms.bar.revealIgnoreApps=' "$tmp/corners"

run_panel reveal-ignore 'virt-manager, org.gnome.Podcasts' >"$tmp/ignore"
grep -q 'applied to DMS settings' "$tmp/ignore"
jq -e '.barConfigs[0].revealIgnoreApps == ["virt-manager","org.gnome.Podcasts"]' \
    "$tmp/config/dms/settings.json" >/dev/null

run_panel reveal-ignore status | grep -q '^dms.bar.revealIgnoreApps=virt-manager,org.gnome.Podcasts$'

run_panel reveal-ignore clear >/dev/null
jq -e '.barConfigs[0].revealIgnoreApps == []' \
    "$tmp/config/dms/settings.json" >/dev/null

if run_panel reveal-ignore 'bad id!' >"$tmp/badignore" 2>&1; then
    echo 'panel reveal-ignore accepted an invalid app id' >&2
    exit 1
fi
grep -q 'app ids allow' "$tmp/badignore"

run_panel reveal-corners on >/dev/null
jq -e '.barConfigs[0].revealCornersOnly == true' \
    "$tmp/config/dms/settings.json" >/dev/null

run_panel reveal-corner-size 240 >/dev/null
jq -e '.barConfigs[0].revealCornerSize == 240' \
    "$tmp/config/dms/settings.json" >/dev/null

run_panel suppress on >/dev/null
jq -e '.barConfigs[0].revealSuppressed == true' \
    "$tmp/config/dms/settings.json" >/dev/null

run_panel suppress toggle >/dev/null
jq -e '.barConfigs[0].revealSuppressed == false' \
    "$tmp/config/dms/settings.json" >/dev/null

run_panel suppress toggle >/dev/null
jq -e '.barConfigs[0].revealSuppressed == true' \
    "$tmp/config/dms/settings.json" >/dev/null

run_panel suppress off >/dev/null
jq -e '.barConfigs[0].revealSuppressed == false' \
    "$tmp/config/dms/settings.json" >/dev/null

run_panel reveal-corners off >/dev/null
jq -e '.barConfigs[0].revealCornersOnly == false' \
    "$tmp/config/dms/settings.json" >/dev/null

if run_panel reveal-corners bogus >"$tmp/badcorners" 2>&1; then
    echo 'panel reveal-corners accepted an invalid mode' >&2
    exit 1
fi
grep -q 'reveal-corners must be on|off|status' "$tmp/badcorners"

if run_panel reveal-corner-size 10 >"$tmp/badsize" 2>&1; then
    echo 'panel reveal-corner-size accepted an out-of-range value' >&2
    exit 1
fi
grep -q 'reveal-corner-size must be 24-1200' "$tmp/badsize"

if run_panel delay 9000 >"$tmp/bad" 2>&1; then
    echo 'panel delay accepted an out-of-range value' >&2
    exit 1
fi
grep -q '^reveal_delay=300$' "$tmp/config/dms-companion/panel.conf"
grep -q '^fullscreen_only=false$' "$tmp/config/dms-companion/panel.conf"

printf '%s\n' 'panel cli test: OK'
