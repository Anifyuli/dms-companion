#!/bin/sh
# Regression: BlueZ auto power-on during resume must not overwrite saved power.
set -eu

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

cat >"$tmp/gdbus" <<EOF
#!/bin/sh
printf '%s\n' "\$*" >>"$tmp/gdbus.calls"
case "\$1" in
    introspect)
        printf '%s\n' 'node /org/bluez/hci0'
        ;;
    call)
        case "\$*" in
            *Properties.Get*) printf '%s\n' '<false>' ;;
        esac
        ;;
    monitor)
        case "\$*" in
            *org.freedesktop.login1*)
                printf '%s\n' ':1.0 /org/freedesktop/login1 org.freedesktop.login1.Manager PrepareForSleep'
                printf '%s\n' '   boolean true'
                printf '%s\n' ':1.0 /org/freedesktop/login1 org.freedesktop.login1.Manager PrepareForSleep'
                printf '%s\n' '   boolean false'
                sleep 5
                ;;
            *org.bluez*)
                sleep 1
                printf '%s\n' ':1.0 /org/bluez/hci0 org.freedesktop.DBus.Properties PropertiesChanged org.bluez.Adapter1 Powered <true>'
                sleep 5
                ;;
        esac
        ;;
esac
EOF
chmod +x "$tmp/gdbus"

mkdir -p "$tmp/state/bluetooth"
printf 'false\n' >"$tmp/state/bluetooth/power"

XDG_STATE_HOME="$tmp/state" PATH="$tmp:$PATH" timeout 4 "$bin" bluetooth daemon >/dev/null 2>&1 || true

test "$(cat "$tmp/state/bluetooth/power")" = false
if grep -q 'Powered <true>' "$tmp/gdbus.calls"; then
    printf '%s\n' 'resume powered the adapter on' >&2
    exit 1
fi
grep -q 'Powered <false>' "$tmp/gdbus.calls"

printf '%s\n' 'bluetooth resume test: OK'
