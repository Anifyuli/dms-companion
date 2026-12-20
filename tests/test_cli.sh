#!/bin/sh
# Integration smoke test: workspace cycling must reach Niri after wrap-around.
set -eu

bin=$1
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

cat >"$tmp/niri" <<EOF
#!/bin/sh
case "\$1 \$2 \$3" in
    "msg --json focused-output")
        printf '%s\\n' '{"name":"TEST-OUT"}'
        ;;
    "msg --json workspaces")
        printf '%s\\n' '[{"idx":1,"output":"TEST-OUT","is_focused":true},{"idx":2,"output":"TEST-OUT","is_focused":false}]'
        ;;
    *)
        printf '%s\\n' "\$*" >>"$tmp/calls"
        ;;
esac
EOF
chmod +x "$tmp/niri"

"$bin" --help >"$tmp/help"
grep -q 'libreoffice-icons list' "$tmp/help"
grep -q 'Print installed LibreOffice icon styles' "$tmp/help"
grep -q 'One-time root fix' "$tmp/help"

NIRI_SOCKET=test PATH="$tmp:$PATH" "$bin" workspace next
grep -q 'msg action focus-workspace 2' "$tmp/calls"
printf '%s\n' 'cli test: OK'
