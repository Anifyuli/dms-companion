# dms-companion

`dms-companion` is a small C program that fills the gaps around a DMS
desktop: compositor-aware workspace cycling with wrap-around, Flatpak
icon-theme synchronization on light/dark switches, Papirus icon recoloring
from the DMS palette, configurable LibreOffice icon and theme sync, Kitty
color reloads when DMS rewrites its theme files, Kvantum theme switching on
light/dark changes, Bluetooth adapter power-state persistence, and headless
panel autohide configuration.

Workspace cycling auto-detects the session compositor and speaks its native
IPC: Niri (tested), plus Hyprland, Sway, Scroll, Miracle WM and MangoWC
(implemented but untested).

It ships as one C executable, six optional systemd user daemons, and one
systemd system oneshot. An optional separate Qt 6 / QML Material binary,
`dms-companion-gui`, is a control plane only: it syncs splash choices 1:1
with the detected Quickshell splash, previews with real Quickshell, edits
DMS keybinds and compositor binds, manages panel autohide, toggles services,
and edits the LibreOffice icon family. The CLI, daemons, and state stay
headless and have no Qt dependency. Existing state files are reused, so
switching from the old scripts does not reset your theme or Bluetooth state.

| Windowed | Maximized |
| --- | --- |
| <img src="docs/assets/gui-windowed.png" alt="Dux Modular Shell Companion GUI — windowed" width="320" /> | <img src="docs/assets/gui.png" alt="Dux Modular Shell Companion GUI — maximized" width="620" /> |

## Why it exists

DMS already drives most desktop settings, but eight behaviors needed glue:

- Supported compositors have no native wrap-around for workspace cycling,
  and DMS does not provide one either.
- Flatpak apps keep their own GSettings database, so host icon-theme changes
  from DMS never reach them.
- Papirus icons ship in fixed colors, so they do not follow the DMS palette
  without regenerating the icon SVGs.
- LibreOffice's `Automatic` icon mode uses hardcoded light/dark pairs and
  does not switch the selected icon family and its dark variant. Its
  appearance detection can also stay light when DMS is dark.
- Kitty watches only `kitty.conf`, not the DMS-generated files included from
  it, so new DMS colors stay invisible until something else reloads the
  config.
- Kvantum keeps its selected SVG theme across palette changes, so a single
  dark or light theme cannot keep button contrast in both DMS modes.
- BlueZ auto-enables the adapter at boot, but the user's last on/off choice
  is lost unless it is saved and replayed before the greeter starts.
- DMS owns panel hover/reveal, but autohide settings need a headless
  configuration path instead of cursor polling from a companion daemon.

## Features

| Feature | Command | Daemon |
| --- | --- | --- |
| Cycle workspaces on the focused output, with wrap-around (Niri, Hyprland, Sway, Scroll, Miracle WM, MangoWC) | `dms-companion workspace next\|prev` | no |
| Apply one icon theme inside every installed Flatpak app | `dms-companion flatpak-icons apply` | no |
| Mirror DMS light/dark icon themes into Flatpak apps | `dms-companion flatpak-icons daemon` | `dms-companion-icons.service` |
| Recolor Papirus icons from the current DMS palette | `dms-companion papirus-icons apply` | no |
| Keep Papirus icons in sync with DMS palette changes | `dms-companion papirus-icons daemon` | `dms-companion-papirus-icons.service` |
| Apply the selected icon family and DMS appearance in native LibreOffice | `dms-companion libreoffice-icons apply` | no |
| Mirror DMS light/dark mode into LibreOffice icons and theme | `dms-companion libreoffice-icons daemon` | `dms-companion-libreoffice-icons.service` |
| Reload Kitty config so DMS colors reach the terminal | `dms-companion kitty apply` | no |
| Reload Kitty config when DMS rewrites its colors | `dms-companion kitty daemon` | `dms-companion-kitty.service` |
| Select the Kvantum theme matching the current DMS mode | `dms-companion kvantum apply` | no |
| Switch Kvantum themes when DMS changes light/dark mode | `dms-companion kvantum daemon` | `dms-companion-kvantum.service` |
| Refresh the dms-greeter per-user theme slot | `dms-companion greeter sync` | no |
| Keep the greeter theme slot in sync with DMS theme changes | `dms-companion greeter daemon` | `dms-companion-greeter.service` |
| Apply newest saved Bluetooth power before the greeter | `dms-companion bluetooth apply-saved` | `dms-companion-bluetooth-early.service` |
| Toggle Bluetooth power and save the result | `dms-companion bluetooth toggle` | no |
| Restore/save Bluetooth power state | `dms-companion bluetooth daemon` | `dms-companion-bluetooth.service` |
| One-time Bluetooth boot fix | `dms-companion bluetooth root-fix` | no |
| Inspect/apply panel autohide, reveal delay, and corner reveal | `dms-companion panel status\|reload\|enable\|disable\|fullscreen\|delay\|target\|reveal-corners\|reveal-corner-size\|reveal-ignore\|suppress` | no |
| Rebuild/revert the patched DMS shell overlay | `dms-companion shell status\|apply\|restore` | no |
| Control the desktop from a Material GUI: splash editor, actions, panel, keybinds, status | `dms-companion-gui` | no |

## Requirements

Runtime dependencies:

- `glib2` for `gdbus`
- `jq` for parsing compositor IPC JSON (Niri, Hyprland, sway-like IPC, Mango)
- `coreutils` for `timeout`
- `polkit` for `pkexec`

Optional integrations:

- `dms` — reads `theme getMode` and `settings get iconThemeDark|Light`
- a supported compositor for `workspace next|prev` — Niri (tested), or
  Hyprland, Sway, Scroll, Miracle WM and MangoWC (implemented, untested)
- `flatpak` — applies the icon theme inside each app
- `papirus-icon-theme` — source `Papirus-Dark` and `Papirus-Light` themes
  used by DMS and by the palette-driven folder generator
- `libreoffice` — native LibreOffice icon and theme sync
- `libreoffice-icon-theme-papirus` — default icon family; install the
  matching package for another selected family
- `kvantum` — Qt theme engine; `DmsGnomish` and `DmsGnomishLight` must be
  installed for `kvantum apply|daemon` to change the visible theme

Optional GUI packages require `dms` and `quickshell`; both names are
overridable in packaging. The GUI binary also needs Qt 6 Core, Gui, Qml,
Quick, Network, and Qt Quick Controls. `dms-companion-gui-splash` installs
a splash unit whose `ConditionHost` comes from `DMS_SPLASH_HOST` at build
time. The default `!*` matches no hostname, so the unit stays inert until
a pattern is configured.

## Quick start

Commands use `$` for a normal-user shell; root actions go through `sudo`.

### Fedora / EPEL 10 (Copr)

<p>
  <img src="https://cdn.simpleicons.org/fedora/51A2DA" alt="Fedora" height="28" />
  <img src="https://docs.fedoraproject.org/en-US/epel/_images/epel-logo.svg" alt="EPEL" height="28" />
</p>

```sh
$ sudo dnf install 'dnf-command(copr)'
$ sudo dnf copr enable anifyuliansyah/dms-companion
$ sudo dnf install dms-companion
```

Compatible with **Fedora 43, 44, 45** and **EPEL 10** on `x86_64` and
`aarch64`. On EPEL 10, install `epel-release` first.

### openSUSE (OBS)

<p><img src="https://cdn.simpleicons.org/opensuse/73BA25" alt="openSUSE" height="28" /></p>

```sh
$ sudo zypper ar -f \
    https://download.opensuse.org/repositories/home:/shukaku/openSUSE_Tumbleweed/home:shukaku.repo
$ sudo zypper --gpg-auto-import-keys refresh
$ sudo zypper install dms-companion
```

Compatible with **openSUSE Tumbleweed**, **Slowroll**, and **Leap 16.1** —
swap `openSUSE_Tumbleweed` in the URL for `openSUSE_Slowroll` or `16.1`.
Tumbleweed and Slowroll publish `x86_64` packages; Leap 16.1 publishes both
`x86_64` and `aarch64`.

### Debian / Ubuntu (OBS)

<p>
  <img src="https://cdn.simpleicons.org/debian/A81D33" alt="Debian" height="28" />
  <img src="https://cdn.simpleicons.org/ubuntu/E95420" alt="Ubuntu" height="28" />
</p>

```sh
$ sudo install -d /etc/apt/keyrings
$ curl -fsSL "https://download.opensuse.org/repositories/home:/shukaku/Debian_13/Release.key" \
    | gpg --dearmor | sudo tee /etc/apt/keyrings/home_shukaku.gpg > /dev/null
$ echo "deb [signed-by=/etc/apt/keyrings/home_shukaku.gpg arch=amd64] https://download.opensuse.org/repositories/home:/shukaku/Debian_13/ ./" \
    | sudo tee /etc/apt/sources.list.d/home-shukaku.list
$ sudo apt update
$ sudo apt install dms-companion
```

Compatible with **Debian 13, Debian Testing, Debian Unstable** and
**xUbuntu 26.04 / 26.10** on `amd64` — swap `Debian_13` in both URLs for the
matching repository name. Other Debian/Ubuntu releases can build the
package from source or request a new OBS repository.

### Other distributions

<p><img src="https://cdn.simpleicons.org/archlinux/1793D1" alt="Arch Linux" height="28" /></p>

Arch Linux users can build with the [PKGBUILD](packaging/PKGBUILD) (see
[Packaging](#packaging)); any other distro can build from source below.

### Build from source

```sh
$ git clone https://github.com/Anifyuli/dms-companion.git
$ cd dms-companion
$ make
$ make test
$ ./build/dms-companion --help
```

Build and smoke-test the optional GUI separately:

```sh
$ make gui
$ make test-gui
$ ./build/dms-companion-gui
```

Install into a staging root:

```sh
$ make DESTDIR=/tmp/dms-companion-root install
$ make DESTDIR=/tmp/dms-companion-root install-gui
$ make DESTDIR=/tmp/dms-companion-root install-splash DMS_SPLASH_HOST='*MyHost*'
```

### Desktop setup

1. Replace legacy script paths in your compositor binds with
   `dms-companion workspace next|prev` — e.g. in `~/.config/niri/dms/binds.kdl`
   for Niri, or through the GUI Inputs page, which writes Niri, Hyprland and
   MangoWC binds via `dms keybinds` (Sway, Scroll and Miracle WM stay
   read-only there).
2. Enable `dms-companion-icons.service`,
   `dms-companion-papirus-icons.service`, `dms-companion-kvantum.service`,
   and `dms-companion-bluetooth.service` as described in
   [systemd units](docs/en/USAGE.md#system-unit-and-user-daemons) of the
   usage guide.
3. Reboot once so the pre-greeter Bluetooth unit applies the saved power
   state.
4. Run `dms-companion papirus-icons apply` once to build the current palette
   themes, then run `dms-companion flatpak-icons apply` after installing a
   new Flatpak app.
5. Optional: run `dms-companion libreoffice-icons list` to see installed
   icon styles, set one in
   `~/.config/dms-companion/libreoffice-icons.conf`, then run
   `dms-companion libreoffice-icons apply`. It syncs icons and the
   dark/light theme together.

## Command reference

```text
dms-companion --help
dms-companion workspace next|prev
dms-companion flatpak-icons apply|daemon
dms-companion papirus-icons apply|daemon
dms-companion libreoffice-icons apply|list|daemon
dms-companion kitty apply|daemon
dms-companion kvantum apply|daemon
dms-companion bluetooth apply-saved|toggle|daemon|root-fix
dms-companion panel status|reload|enable|disable|fullscreen|delay|target|reveal-corners|reveal-corner-size|reveal-ignore|suppress
dms-companion shell status|apply|restore
```

Per-command behavior, compositor IPC details, daemon internals, state files,
and troubleshooting live in the usage guides and the man page — see
[Documentation](#documentation).

## Packaging

Source tarballs come from `make dist`. RPM packagers build the spec in a
mock chroot:

```sh
$ make dist
$ cp dms-companion-0.8.4.tar.gz ~/rpmbuild/SOURCES/
$ cp dms-companion.spec ~/rpmbuild/SPECS/
$ rpmbuild -ba ~/rpmbuild/SPECS/dms-companion.spec
```

The RPM spec enables the GUI and splash subpackages by default; pass
`--without gui` for a CLI-only build. DMS and Quickshell package names
differ across repos — override `dms_provider`/`quickshell_provider` (RPM)
or `_dms_provider`/`_quickshell_provider` (PKGBUILD, via env vars) when
needed, and set `dms_splash_host`/`_dms_splash_host` to a hostname glob for
the splash unit (`!*` default keeps it inert). The spec declares
`ExclusiveArch: x86_64 aarch64`.

Arch users build all three packages with `makepkg -si` next to
`packaging/PKGBUILD` (`sha256sums` is `SKIP` for local builds — set the real
hash before publishing to the AUR).

OBS builds from a git checkout (`packaging/obs/_service`) and auto-detects
the root `dms-companion.spec`, the scmsync variant without `Source0`;
`packaging/dms-companion.spec` is the tarball variant used by Copr and
local `rpmbuild`.

Published artifacts:

- Fedora / EPEL 10 — [Copr `anifyuliansyah/dms-companion`](https://copr.fedorainfracloud.org/coprs/anifyuliansyah/dms-companion/)
- openSUSE / Debian / Ubuntu — OBS project [`home:shukaku`](https://build.opensuse.org/project/show/home:shukaku)

## Documentation

- 🇬🇧 [English usage guide](docs/en/USAGE.md) — install, commands, daemons,
  GUI, state files, troubleshooting
- 🇮🇩 [Panduan penggunaan (Bahasa Indonesia)](docs/id/PANDUAN.md)
- `man/dms-companion.1` — installed man page

## Design notes

The program is written in C and orchestrates existing desktop tools through
`execvp`. It does not implement its own D-Bus, JSON, or Flatpak client —
protocol handling stays with `gdbus`, `jq`, and `flatpak`. Pure decision
logic lives in `src/core.c` and is unit-tested separately from process
spawning. The Qt/QML GUI is a separate binary that calls the headless CLI
through `QProcess`; it does not link `src/core.c`, write state, or draw the
splash. Splash rendering and panel hover/reveal stay in Quickshell and DMS.

## Safety notes

`bluetooth root-fix` changes system Bluetooth configuration and masks
systemd rfkill units. It requires root via `pkexec` and should be run once,
only when the adapter is being re-blocked after reboot. All other commands
run as the normal user. They write under `XDG_STATE_HOME`;
`libreoffice-icons` also writes `SymbolStyle`, `ApplicationAppearance`,
`CurrentColorScheme`, and `UseOnlyWhiteDocBackground` in the active
LibreOffice user profile when LibreOffice is closed.

## Credits

| Logo | Project | Used for |
| --- | --- | --- |
| <img src="https://raw.githubusercontent.com/niri-wm/niri/main/docs/wiki/logo/niri-logo.svg" alt="Niri logo" width="96"> | [Niri](https://github.com/niri-wm/niri) | Workspace IPC and keybindings |
| <img src="https://raw.githubusercontent.com/duxlabs-dev/dux-shell/master/assets/duxlogo.svg" alt="Dux Shell logo" width="96"> | [Dux Shell](https://github.com/duxlabs-dev/dux-shell) | DMS desktop integration |

Credit logos load from upstream URLs. The adapted GUI icon is bundled under
`gui/assets` with its upstream notice in `gui/assets/ICON-NOTICE.md`.

## License

MIT. See `LICENSE`. This matches the license used by Dux Shell. The GUI icon
notice is installed with the GUI package.
