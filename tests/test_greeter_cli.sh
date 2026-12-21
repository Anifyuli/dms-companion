#!/bin/sh
# greeter sync/daemon must drive `dms-greeter sync --profile` on theme changes.
set -eu

bin=$1
tmp=$(mktemp -d)
daemon_pid=
log="$tmp/greeter.log"
config_dir="$tmp/config"
state_dir="$tmp/state"
settings="$config_dir/dms/settings.json"

cleanup() {
    if [ -n "$daemon_pid" ]; then
        kill "$daemon_pid" 2>/dev/null || true
        wait "$daemon_pid" 2>/dev/null || true
    fi
    rm -rf "$tmp"
}
trap cleanup EXIT

mkdir -p "$tmp/bin" "$tmp/home" "$config_dir/dms" "$state_dir/dms"

cat >"$tmp/bin/dms-greeter" <<EOF
#!/bin/sh
printf '%s\n' "\$*" >> "$log"
EOF
chmod +x "$tmp/bin/dms-greeter"

"$bin" --help >"$tmp/help"
grep -q 'greeter sync' "$tmp/help"
grep -q 'greeter daemon' "$tmp/help"

if PATH="$tmp/empty" HOME="$tmp/home" "$bin" greeter sync 2>"$tmp/err"; then
    echo "greeter sync should fail without dms-greeter" >&2
    exit 1
fi
grep -q 'dms-greeter not found' "$tmp/err"

export GREETER_LOG="$log"
PATH="$tmp/bin:$PATH" HOME="$tmp/home" XDG_CONFIG_HOME="$config_dir" \
    XDG_STATE_HOME="$state_dir" "$bin" greeter sync >"$tmp/sync.out"
grep -q 'sync --profile' "$log"

: >"$log"
PATH="$tmp/bin:$PATH" HOME="$tmp/home" XDG_CONFIG_HOME="$config_dir" \
    XDG_STATE_HOME="$state_dir" "$bin" greeter daemon >"$tmp/daemon.out" 2>&1 &
daemon_pid=$!

sleep 1
touch "$settings"
sleep 3

count=$(wc -l <"$log" | tr -d ' ')
if [ "$count" -lt 2 ]; then
    echo "daemon did not resync after settings.json changed" >&2
    cat "$tmp/daemon.out" >&2
    exit 1
fi
kill "$daemon_pid" 2>/dev/null || true
wait "$daemon_pid" 2>/dev/null || true
daemon_pid=
