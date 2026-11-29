#!/bin/sh
# Regression: BlueZ adapter reinitialization must not overwrite saved power.
set -eu

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

printf 'true\n' >"$tmp/current"

cat >"$tmp/gdbus" <<EOF
#!/bin/sh
printf '%s\n' "\$*" >>"$tmp/gdbus.calls"
case "\$1" in
    introspect)
        printf '%s\n' 'node /org/bluez/hci0'
        ;;
    call)
        case "\$*" in
            *Properties.Set*)
                for arg do last=\$arg; done
                printf '%s\n' "\$last" | tr -d '<>' >"$tmp/current"
                ;;
            *Properties.Get*) printf '<%s>\n' "\$(cat "$tmp/current")" ;;
        esac
        ;;
    monitor)
        case "\$*" in
            *org.freedesktop.login1*)
                sleep 5
                ;;
            *org.bluez*)
                sleep 1
                printf 'false\n' >"$tmp/current"
                printf '%s\n' ':1.0 /org/bluez/hci0 org.freedesktop.DBus.Properties PropertiesChanged org.bluez.Adapter1 Powered <false>'
                printf '%s\n' ':1.0 /org/bluez/hci0 org.freedesktop.DBus.ObjectManager InterfacesAdded /org/bluez/hci0 {}'
                sleep 5
                ;;
        esac
        ;;
esac
EOF
chmod +x "$tmp/gdbus"

mkdir -p "$tmp/state/bluetooth"
printf 'true\n' >"$tmp/state/bluetooth/power"

XDG_STATE_HOME="$tmp/state" PATH="$tmp:$PATH" timeout 4 "$bin" bluetooth daemon >/dev/null 2>&1 || true

test "$(cat "$tmp/state/bluetooth/power")" = true
grep -q 'Powered <true>' "$tmp/gdbus.calls"

printf '%s\n' 'bluetooth reinit test: OK'
