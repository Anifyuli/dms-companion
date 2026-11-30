#!/bin/sh
# kvantum apply/daemon must select the theme that matches the DMS mode.
set -eu

bin=$1
tmp=$(mktemp -d)
daemon_pid=
kvconfig="$tmp/config/Kvantum/kvantum.kvconfig"
scheme="$tmp/home/.local/share/color-schemes/DankMatugen.colors"

cleanup() {
    if [ -n "$daemon_pid" ]; then
        kill "$daemon_pid" 2>/dev/null || true
        wait "$daemon_pid" 2>/dev/null || true
    fi
    rm -rf "$tmp"
}
trap cleanup EXIT

mkdir -p "$tmp/bin" "$tmp/config" "$tmp/home/.local/share/color-schemes"

"$bin" --help >"$tmp/help"
grep -q 'kvantum apply' "$tmp/help"
grep -q 'kvantum daemon' "$tmp/help"
grep -q 'DankMatugen.colors' "$tmp/help"

write_dms() {
    cat >"$tmp/bin/dms" <<EOF
#!/bin/sh
printf '%s\n' '$1'
EOF
    chmod +x "$tmp/bin/dms"
}

run_apply() {
    PATH="$tmp/bin:$PATH" HOME="$tmp/home" XDG_CONFIG_HOME="$tmp/config" \
        "$bin" kvantum apply
}

write_dms light
run_apply >"$tmp/out"
grep -q 'Kvantum theme=DmsGnomishLight' "$tmp/out"
grep -q '^theme=DmsGnomishLight$' "$kvconfig"

write_dms dark
run_apply >"$tmp/out"
grep -q 'Kvantum theme=DmsGnomish' "$tmp/out"
grep -q '^theme=DmsGnomish$' "$kvconfig"

# Without DMS IPC, the generated Qt color scheme decides the mode.
cat >"$tmp/bin/dms" <<'EOF'
#!/bin/sh
exit 1
EOF
chmod +x "$tmp/bin/dms"
printf '[Colors:Window]\nBackgroundNormal=251,241,199\n' >"$scheme"
run_apply >"$tmp/out"
grep -q 'Kvantum theme=DmsGnomishLight' "$tmp/out"
grep -q '^theme=DmsGnomishLight$' "$kvconfig"

# The daemon follows later rewrites of that color scheme.
PATH="$tmp/bin:$PATH" HOME="$tmp/home" XDG_CONFIG_HOME="$tmp/config" \
    "$bin" kvantum daemon >"$tmp/daemon.log" 2>&1 &
daemon_pid=$!
sleep 2
printf '[Colors:Window]\nBackgroundNormal=40,40,40\n' >"$scheme"

i=0
while [ "$i" -lt 10 ]; do
    if grep -q '^theme=DmsGnomish$' "$kvconfig"; then
        break
    fi
    sleep 1
    i=$((i + 1))
done
grep -q '^theme=DmsGnomish$' "$kvconfig"
grep -q 'Kvantum theme=DmsGnomish' "$tmp/daemon.log"

printf '%s\n' 'kvantum cli test: OK'
