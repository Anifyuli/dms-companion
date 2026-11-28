#!/bin/sh
# Integration smoke test: Powered must be set with exactly one value argument.
set -eu

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

cat >"$tmp/gdbus" <<EOF
#!/bin/sh
printf '%s\\n' "\$*" >>"$tmp/gdbus.calls"
case "\$1" in
    introspect)
        printf '%s\\n' 'node /org/bluez/hci0'
        ;;
    call)
        case "\$*" in
            *Properties.Get*) printf '%s\\n' '<true>' ;;
        esac
        ;;
esac
EOF
chmod +x "$tmp/gdbus"

XDG_STATE_HOME="$tmp/state" PATH="$tmp:$PATH" "$bin" bluetooth toggle >"$tmp/out"

grep -q '^call --system --dest org.bluez --object-path /org/bluez/hci0 --method org.freedesktop.DBus.Properties.Set org.bluez.Adapter1 Powered <false>$' "$tmp/gdbus.calls"
test "$(cat "$tmp/out")" = false
test "$(cat "$tmp/state/bluetooth/power")" = false
printf '%s\n' 'bluetooth cli test: OK'
