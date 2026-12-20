#!/bin/sh
# Regression: Bluetooth toggle drives BlueZ, verifies real adapter power, and
# persists only that verified value. pkexec runs only for a real rfkill soft
# block, not for every power-on.
set -eu

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

reset() {
    rm -rf "$tmp/state"
    rm -f "$tmp/gdbus.calls" "$tmp/rfkill.calls" "$tmp/pkexec.calls" "$tmp/unblocked"
}

# Stateful BlueZ mock: initial Powered is read from $tmp/power.
cat >"$tmp/gdbus" <<EOF
#!/bin/sh
printf '%s\n' "\$*" >>"$tmp/gdbus.calls"
case "\$1" in
    introspect)
        printf '%s\n' 'node /org/bluez/hci0'
        ;;
    call)
        case "\$*" in
            *Properties.Get*) cat "$tmp/power" ;;
            *Properties.Set*)
                for last; do :; done
                # A real rfkill soft block makes BlueZ refuse the Set.
                if [ "\$SOFT_BLOCK" = 1 ] && [ ! -e "$tmp/unblocked" ]; then
                    exit 1
                fi
                printf '%s\n' "\$last" >"$tmp/power"
                if [ "\$SET_FAIL" = 1 ]; then exit 1; fi
                ;;
        esac
        ;;
esac
exit 0
EOF
chmod +x "$tmp/gdbus"

cat >"$tmp/rfkill" <<EOF
#!/bin/sh
printf '%s\n' "\$*" >>"$tmp/rfkill.calls"
if [ "\$1" = "unblock" ]; then
    # rfkill unblock works unprivileged on a normal session; RFKILL_DENY
    # simulates a locked-down system where it must fail.
    if [ "\$RFKILL_DENY" = 1 ]; then exit 1; fi
    : >"$tmp/unblocked"
    exit 0
fi
if [ "\$SOFT_BLOCK" = 1 ] && [ ! -e "$tmp/unblocked" ]; then
    printf '0: hci0: Bluetooth\n\tSoft blocked: yes\n\tHard blocked: no\n'
else
    printf '0: hci0: Bluetooth\n\tSoft blocked: no\n\tHard blocked: no\n'
fi
EOF
chmod +x "$tmp/rfkill"

cat >"$tmp/pkexec" <<EOF
#!/bin/sh
printf '%s\n' "\$*" >>"$tmp/pkexec.calls"
: >"$tmp/unblocked"
exit 0
EOF
chmod +x "$tmp/pkexec"

run() {
    XDG_STATE_HOME="$tmp/state" PATH="$tmp:$PATH" \
        SET_FAIL="$1" SOFT_BLOCK="$2" RFKILL_DENY="${3:-0}" "$bin" bluetooth toggle
}

# Power off through BlueZ with rfkill clear: no pkexec, verified false saved.
reset
printf '<true>\n' >"$tmp/power"
out=$(run 0 0)
test "$out" = false
grep -q 'call --system --dest org.bluez --object-path /org/bluez/hci0 --method org.freedesktop.DBus.Properties.Set org.bluez.Adapter1 Powered <false>' "$tmp/gdbus.calls"
test "$(cat "$tmp/state/bluetooth/power")" = false
test ! -e "$tmp/pkexec.calls"

# Power on through BlueZ with rfkill clear: still no pkexec, verified true saved.
reset
printf '<false>\n' >"$tmp/power"
out=$(run 0 0)
test "$out" = true
grep -q 'Properties.Set org.bluez.Adapter1 Powered <true>' "$tmp/gdbus.calls"
test "$(cat "$tmp/state/bluetooth/power")" = true
# A clean power-on never consults rfkill: no pkexec, no rfkill call.
test ! -e "$tmp/pkexec.calls"
test ! -e "$tmp/rfkill.calls"

# Failed BlueZ Set must fail the command and leave no saved state behind.
reset
printf '<false>\n' >"$tmp/power"
if out=$(run 1 0 2>/dev/null); then
    echo 'toggle must fail when BlueZ Set fails' >&2
    exit 1
fi
test ! -e "$tmp/state/bluetooth/power"

# A real rfkill soft block is cleared by the unprivileged unblock first;
# pkexec only fires when rfkill itself refuses.
reset
printf '<false>\n' >"$tmp/power"
out=$(run 0 1)
test "$out" = true
test ! -e "$tmp/pkexec.calls"
grep -q 'unblock bluetooth' "$tmp/rfkill.calls"
grep -q 'Properties.Set org.bluez.Adapter1 Powered <true>' "$tmp/gdbus.calls"
test "$(cat "$tmp/state/bluetooth/power")" = true

reset
printf '<false>\n' >"$tmp/power"
out=$(run 0 1 1)
test "$out" = true
test -e "$tmp/pkexec.calls"
grep -q 'Properties.Set org.bluez.Adapter1 Powered <true>' "$tmp/gdbus.calls"
test "$(cat "$tmp/state/bluetooth/power")" = true

printf '%s\n' 'bluetooth cli test: OK'
