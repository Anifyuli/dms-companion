#!/usr/bin/env python3
"""Small CLI + daemons that fill gaps between DMS, Niri and Flatpak."""

from __future__ import annotations

import argparse
import json
import os
import re
import signal
import subprocess
import sys
import time
from contextlib import contextmanager
from pathlib import Path

STATE_HOME = Path(os.environ.get("XDG_STATE_HOME", Path.home() / ".local" / "state"))
ICON_CACHE = STATE_HOME / "dms-flatpak-icons"
BLUETOOTH_STATE = STATE_HOME / "bluetooth" / "power"
SYSTEMD_RFKILL_FILES = "/var/lib/systemd/rfkill/*bluetooth*"


def parse_dms_value(text: str) -> str:
    value = text.splitlines()[0].strip() if text else ""
    if len(value) >= 2 and value[0] == value[-1] == '"':
        value = value[1:-1]
    return value


def parse_color_scheme(line: str) -> str | None:
    if "SettingChanged" not in line:
        return None
    if "'org.gnome.desktop.interface', 'color-scheme'" not in line:
        return None
    if "prefer-dark" in line:
        return "dark"
    if "prefer-light" in line or "'default'" in line:
        return "light"
    return None


def select_workspaces(workspaces: list[dict], output: str) -> list[dict]:
    selected = [ws for ws in workspaces if ws.get("output") == output]
    return sorted(selected, key=lambda ws: ws["idx"])


def workspace_target(workspaces: list[dict], direction: str) -> int | None:
    if len(workspaces) < 2:
        return None

    indexes = [ws["idx"] for ws in workspaces]
    focused = next((ws["idx"] for ws in workspaces if ws.get("is_focused")), None)
    if focused is None:
        return indexes[0]

    if direction == "next":
        return indexes[0] if focused == indexes[-1] else indexes[indexes.index(focused) + 1]
    return indexes[-1] if focused == indexes[0] else indexes[indexes.index(focused) - 1]


def flatpak_apps(text: str) -> list[str]:
    return [line.strip() for line in text.splitlines() if line.strip()]


def should_apply(cached: str, mode: str, theme: str, force: bool = False) -> bool:
    return force or cached != f"{mode}:{theme}"


def run(argv: list[str], timeout: int | None = None) -> subprocess.CompletedProcess[str]:
    try:
        return subprocess.run(argv, text=True, capture_output=True, timeout=timeout)
    except FileNotFoundError as exc:
        raise RuntimeError(f"command not found: {argv[0]}") from exc


def read_state(path: Path) -> str:
    try:
        return path.read_text().strip()
    except FileNotFoundError:
        return ""


def write_state(path: Path, value: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(path.name + ".tmp")
    tmp.write_text(value + "\n")
    os.replace(tmp, path)


@contextmanager
def monitor(argv: list[str]):
    try:
        proc = subprocess.Popen(
            argv, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True
        )
    except FileNotFoundError as exc:
        raise RuntimeError(f"command not found: {argv[0]}") from exc
    try:
        yield proc.stdout
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()


def dms_mode() -> str:
    result = run(["dms", "ipc", "call", "theme", "getMode"])
    mode = parse_dms_value(result.stdout)
    return mode if mode in ("light", "dark") else "dark"


def dms_icon_theme(mode: str) -> str:
    key = "iconThemeLight" if mode == "light" else "iconThemeDark"
    return parse_dms_value(run(["dms", "ipc", "call", "settings", "get", key]).stdout)


def apply_flatpak_theme(theme: str) -> bool:
    try:
        result = run(["flatpak", "list", "--app", "--columns=application"])
    except RuntimeError as exc:
        print(exc, file=sys.stderr)
        return False

    apps = flatpak_apps(result.stdout)
    if not apps:
        print("no Flatpak apps installed")
        return True

    for app in apps:
        try:
            applied = run(
                [
                    "flatpak",
                    "run",
                    "--command=gsettings",
                    app,
                    "set",
                    "org.gnome.desktop.interface",
                    "icon-theme",
                    theme,
                ],
                timeout=90,
            ).returncode == 0
        except (RuntimeError, subprocess.TimeoutExpired):
            applied = False
        print(f"{app}: {theme if applied else 'skipped'}")
    return True


def sync_flatpak_icons(force: bool = False) -> bool:
    mode = dms_mode()
    theme = dms_icon_theme(mode)
    if not theme or theme == "System Default":
        return False
    if not should_apply(read_state(ICON_CACHE), mode, theme, force):
        return False

    print(f"DMS mode={mode} theme={theme} -> Flatpak")
    if not apply_flatpak_theme(theme):
        return False
    write_state(ICON_CACHE, f"{mode}:{theme}")
    return True


def watch_flatpak_icons() -> None:
    current = dms_mode()
    sync_flatpak_icons()
    with monitor(
        ["gdbus", "monitor", "--session", "--dest", "org.freedesktop.portal.Desktop"]
    ) as lines:
        for line in lines:
            mode = parse_color_scheme(line)
            if mode and mode != current:
                current = mode
                sync_flatpak_icons()


def workspace_cycle(direction: str) -> int:
    output = json.loads(run(["niri", "msg", "--json", "focused-output"]).stdout or "{}").get("name")
    if not output or output == "null":
        return 1

    payload = run(["niri", "msg", "--json", "workspaces"]).stdout or "[]"
    workspaces = select_workspaces(json.loads(payload), output)
    target = workspace_target(workspaces, direction)
    if target is None:
        return 0
    run(["niri", "msg", "action", "focus-workspace", str(target)])
    return 0


def bt_adapter() -> str:
    result = run(
        [
            "gdbus",
            "introspect",
            "--system",
            "--dest",
            "org.bluez",
            "--object-path",
            "/org/bluez",
            "--recurse",
        ]
    )
    adapters = sorted(set(re.findall(r"/org/bluez/hci\d+", result.stdout)))
    return adapters[0] if adapters else ""


def bt_powered(adapter: str) -> str:
    result = run(
        [
            "gdbus",
            "call",
            "--system",
            "--dest",
            "org.bluez",
            "--object-path",
            adapter,
            "--method",
            "org.freedesktop.DBus.Properties.Get",
            "org.bluez.Adapter1",
            "Powered",
        ]
    )
    match = re.search(r"\b(true|false)\b", result.stdout)
    return match.group(1) if match else ""


def bt_set_powered(adapter: str, value: str) -> None:
    run(
        [
            "gdbus",
            "call",
            "--system",
            "--dest",
            "org.bluez",
            "--object-path",
            adapter,
            "--method",
            "org.freedesktop.DBus.Properties.Set",
            "org.bluez.Adapter1",
            "Powered",
            f"<{value}>",
        ]
    )


def pkexec_script(script: str) -> bool:
    return subprocess.run(["pkexec", "bash", "-c", script]).returncode == 0


def bluetooth_root_fix() -> int:
    script = f"""
set -e
systemctl mask systemd-rfkill.socket systemd-rfkill.service
sed -i 's/^#AutoEnable=.*/AutoEnable=true/; s/^AutoEnable=.*/AutoEnable=true/' /etc/bluetooth/main.conf
systemctl restart bluetooth
rfkill unblock bluetooth
for f in {SYSTEMD_RFKILL_FILES}; do
    [ -f "$f" ] && printf '0\\n' > "$f" || true
done
"""
    return 0 if pkexec_script(script) else 1


def bluetooth_toggle() -> int:
    adapter = bt_adapter()
    current = bt_powered(adapter) if adapter else read_state(BLUETOOTH_STATE)
    if current not in ("true", "false"):
        current = "false"
    desired = "false" if current == "true" else "true"

    if desired == "true":
        unblock = f"""
set -e
if rfkill list bluetooth 2>/dev/null | grep -q 'Soft blocked: yes'; then
    rfkill unblock bluetooth || exit 1
fi
for f in {SYSTEMD_RFKILL_FILES}; do
    [ -f "$f" ] && printf '0\\n' > "$f" || true
done
"""
        if not pkexec_script(unblock):
            return 1
        for _ in range(15):
            adapter = bt_adapter()
            if adapter:
                break
            time.sleep(1)
        if not adapter:
            print("hci0 tidak muncul setelah unblock", file=sys.stderr)
            return 1
        bt_set_powered(adapter, "true")
    elif adapter:
        bt_set_powered(adapter, "false")

    write_state(BLUETOOTH_STATE, desired)
    print(desired)
    return 0


def watch_bluetooth() -> None:
    while True:
        adapter = bt_adapter()
        if adapter:
            break
        time.sleep(1)

    saved = read_state(BLUETOOTH_STATE)
    if saved in ("true", "false"):
        bt_set_powered(adapter, saved)
    else:
        current = bt_powered(adapter)
        if current:
            write_state(BLUETOOTH_STATE, current)

    with monitor(["gdbus", "monitor", "--system", "--dest", "org.bluez"]) as lines:
        for line in lines:
            if "Powered" not in line:
                continue
            current_adapter = bt_adapter()
            current = bt_powered(current_adapter) if current_adapter else ""
            if current:
                write_state(BLUETOOTH_STATE, current)


def stop_on_sigterm(*_: object) -> None:
    raise KeyboardInterrupt


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog="dms-companion", description="DMS companion utilities for Niri and Flatpak"
    )
    commands = parser.add_subparsers(dest="command", required=True)

    workspace = commands.add_parser("workspace", help="cycle Niri workspaces with wrap-around")
    workspace.add_argument("direction", choices=("next", "prev"))

    icons = commands.add_parser("flatpak-icons", help="mirror DMS icon theme into Flatpak apps")
    icons.add_argument("action", choices=("apply", "daemon"))

    bluetooth = commands.add_parser("bluetooth", help="persist BlueZ power state")
    bluetooth.add_argument("action", choices=("toggle", "daemon", "root-fix"))

    return parser


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        if args.command == "workspace":
            return workspace_cycle(args.direction)
        if args.command == "flatpak-icons":
            if args.action == "daemon":
                signal.signal(signal.SIGTERM, stop_on_sigterm)
                watch_flatpak_icons()
            elif not sync_flatpak_icons(force=True):
                print("nothing to sync")
            return 0
        if args.command == "bluetooth":
            if args.action == "toggle":
                return bluetooth_toggle()
            if args.action == "root-fix":
                return bluetooth_root_fix()
            signal.signal(signal.SIGTERM, stop_on_sigterm)
            watch_bluetooth()
    except (RuntimeError, json.JSONDecodeError, KeyError, OSError) as exc:
        print(f"dms-companion: {exc}", file=sys.stderr)
        return 1
    except KeyboardInterrupt:
        return 0
    return 0


if __name__ == "__main__":
    sys.exit(main())
