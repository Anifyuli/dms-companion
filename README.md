# dms-companion

`dms-companion` is a small C program that fills the gaps around a DMS
desktop: compositor-aware workspace cycling with wrap-around, Flatpak
icon-theme synchronization on
light/dark switches, Papirus icon recoloring from the DMS palette,
configurable LibreOffice icon and theme sync, Kitty color reloads when DMS
rewrites its theme files, Kvantum theme switching on light/dark changes,
Bluetooth adapter power-state persistence, and headless panel autohide
configuration.

Workspace cycling auto-detects the session compositor and speaks its native
IPC: Niri (tested), plus Hyprland, Sway, Scroll, Miracle WM and MangoWC
(implemented but untested).

It ships as one C executable, six optional systemd user daemons, and one systemd
system oneshot. An optional separate Qt 6 / QML Material binary,
`dms-companion-gui`, is a control plane only: it syncs splash choices 1:1 with
the detected Quickshell splash, previews with real Quickshell, edits DMS keybinds
and Niri binds, manages panel autohide, toggles services, and edits the
LibreOffice icon family. The CLI, daemons, and state stay headless
and have no Qt dependency. Existing state files are reused, so switching from
the old scripts does not reset your theme or Bluetooth state.

## Documentation

- 🇬🇧 [English usage guide](docs/en/USAGE.md)
- 🇮🇩 [Panduan penggunaan (Bahasa Indonesia)](docs/id/PANDUAN.md)

## Why it exists

DMS already drives most desktop settings, but eight behaviors needed glue:

- Supported compositors have no native wrap-around for workspace cycling, and
  DMS does not provide one either.
- Flatpak apps keep their own GSettings database, so host icon-theme changes
  from DMS never reach them.
- Papirus icons ship in fixed colors, so they do not follow the DMS
  palette without regenerating the icon SVGs.
- LibreOffice's `Automatic` icon mode uses hardcoded light/dark pairs and does
  not switch the selected icon family and its dark variant. Its appearance
  detection can also stay light when DMS is dark.
- Kitty watches only `kitty.conf`, not the DMS-generated files included from
  it, so new DMS colors stay invisible until something else reloads the config.
- Kvantum keeps its selected SVG theme across palette changes, so a single dark
  or light theme cannot keep button contrast in both DMS modes.
- BlueZ auto-enables the adapter at boot, but the user's last on/off choice is
  lost unless it is saved and replayed before the greeter starts.
- DMS owns panel hover/reveal, but autohide settings need a headless configuration
  path instead of cursor polling from a companion daemon.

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
- `papirus-icon-theme` — source `Papirus-Dark` and `Papirus-Light` themes used
  by DMS and by the palette-driven folder generator
- `libreoffice` — native LibreOffice icon and theme sync
- `libreoffice-icon-theme-papirus` — default icon family; install the matching
  package for another selected family
- `kvantum` — Qt theme engine; `DmsGnomish` and `DmsGnomishLight` must be
  installed for `kvantum apply|daemon` to change the visible theme

Optional GUI packages require `dms` and `quickshell`; both names are overridable
in packaging. The GUI binary also needs Qt 6 Core, Gui, Qml, Quick, Network,
and Qt Quick Controls. `dms-companion-gui-splash` installs a splash unit whose
`ConditionHost` comes from `DMS_SPLASH_HOST` at build time. The default `!*`
matches no hostname, so the unit stays inert until a pattern is configured.

## Quick start

Commands use `$` for a normal-user shell; root actions go through `sudo`.

### Fedora / EPEL 10 (Copr)

<p>
  <img src="https://cdn.simpleicons.org/fedora/51A2DA" alt="Fedora" height="28" />
  <img src="https://cdn.simpleicons.org/epel/AAAAAA" alt="EPEL" height="28" />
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
matching repository name. Other Debian/Ubuntu releases can build the package
from source or request a new OBS repository.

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

### Shell completion

The package installs command and subcommand completion for Bash, Zsh, and Fish:

| Shell | Installed path |
| --- | --- |
| Bash | `/usr/share/bash-completion/completions/dms-companion` |
| Zsh | `/usr/share/zsh/site-functions/_dms-companion` |
| Fish | `/usr/share/fish/vendor_completions.d/dms-companion.fish` |

Bash and Fish load these automatically. For Zsh, add
`/usr/share/zsh/site-functions` to `fpath` before `compinit` if it is not
already present. Completion files are also available under `completions/` in
the source tree.

### Desktop setup

1. Replace legacy script paths in your compositor binds with
   `dms-companion workspace next|prev` — e.g. in `~/.config/niri/dms/binds.kdl`
   for Niri, or through the GUI Inputs page, which writes Niri, Hyprland and
   MangoWC binds via `dms keybinds` (Sway, Scroll and Miracle WM stay
   read-only there).
2. Enable `dms-companion-icons.service`,
   `dms-companion-papirus-icons.service`, `dms-companion-kvantum.service`, and
   `dms-companion-bluetooth.service` as described in
   [systemd units](#systemd-units).
3. Reboot once so the pre-greeter Bluetooth unit applies the saved power state.
4. Run `dms-companion papirus-icons apply` once to build the current palette
   themes, then run `dms-companion flatpak-icons apply` after installing a new
   Flatpak app.
5. Optional: run `dms-companion libreoffice-icons list` to see installed icon
   styles, set one in
   `~/.config/dms-companion/libreoffice-icons.conf`, then run
   `dms-companion libreoffice-icons apply`. It syncs icons and the dark/light
   theme together.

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

### `workspace next|prev`

Cycles workspaces on the focused output with wrap-around; single-workspace
outputs are a no-op. The compositor is auto-detected from its session socket
(`NIRI_SOCKET`, `HYPRLAND_INSTANCE_SIGNATURE`, `SWAYSOCK`/`I3SOCK`,
`MIRACLESOCK`, `MANGO_INSTANCE_SIGNATURE`) or, when no socket is exported,
from the running compositor process:

| Compositor | IPC used | Status |
| --- | --- | --- |
| Niri | `niri msg --json` | tested |
| Hyprland | `hyprctl -j` + `jq` | implemented, untested |
| Sway | `swaymsg -t get_*` + `jq` | implemented, untested |
| Scroll | `swaymsg`/`scrollmsg` + `jq` | implemented, untested |
| Miracle WM | `i3-msg`/`miracle-msg`/`swaymsg` + `jq` | implemented, untested |
| MangoWC | Mango IPC socket + `jq` | implemented, untested |

Bind it in `~/.config/niri/dms/binds.kdl` (or the equivalent bind in your
compositor's config):

```kdl
Mod+Page_Down { spawn "dms-companion" "workspace" "next"; }
Mod+Page_Up    { spawn "dms-companion" "workspace" "prev"; }
```

### `flatpak-icons apply`

Reads the current DMS mode, resolves the matching `iconThemeDark` or
`iconThemeLight` value, and runs `gsettings` inside every app listed by
`flatpak list --app`. Skips `"System Default"`. Re-run after installing a new
Flatpak app.

### `flatpak-icons daemon`

Applies the current theme once, then watches the freedesktop Settings portal
for `org.gnome.desktop.interface color-scheme` changes. On a real mode change
it re-reads DMS and applies the new theme. Identical `mode:theme` pairs are
cached, so repeated signals do not loop.

### `papirus-icons apply`

Rebuild the Papirus themes from the active DMS palette. The command reads
`~/.local/share/color-schemes/DankMatugenDark.colors` and
`DankMatugenLight.colors`, falling back to `DankMatugen.colors`, then writes
`Papirus-Dark-DMS`, `Papirus-Light-DMS`, and the shared base `Papirus-DMS`
under `~/.local/share/icons`.

Every SVG icon is hue-rotated toward the DMS accent color while preserving
saturation and lightness, so applications, devices, mimetypes, and places all
follow the palette. Folder and `user-*` icons keep their dedicated treatment:
the selection background and alternate colors become the folder body and edge,
sorted by luminance so the body stays lighter, and the selection foreground
becomes the glyph. Neutral colors are left untouched. Papirus directory
symlinks are preserved; links that escape into the base `Papirus` theme are
rewritten to the generated `Papirus-DMS` base (the light theme materializes
its `places` dirs so light folder shades stay correct). `apply` always
regenerates the themes and clears the KDE icon cache.

### `papirus-icons daemon`

Apply the palette once, then check both palette files every second. A palette
change regenerates all themes and triggers a forced Flatpak icon sync so
Flatpak apps see the new icons immediately. Missing target themes are retried
every 30 seconds. The cache key in `$XDG_STATE_HOME/dms-papirus-icons` includes
both theme names and palette fingerprints.

The default suffix is `-DMS`. When the DMS `iconThemeDark`/`iconThemeLight`
setting still points to the legacy `-Gruvbox` names, the daemon updates it to
the generated names automatically. Override `DMS_PAPIRUS_SOURCE_ROOT`,
`DMS_PAPIRUS_ICON_ROOT` (or the legacy `PAPIRUS_GRUVBOX_ICON_ROOT`), and
`DMS_PAPIRUS_SUFFIX` to point the generator at another source or output tree.
After changing the suffix, update `iconThemeDark` and `iconThemeLight` in DMS to
the generated names.

### `libreoffice-icons list`

Prints icon styles installed with LibreOffice, one per line. Names come from
`images_*.zip` in the active LibreOffice share/config directory, so the list
follows the system instead of a built-in family whitelist:

```sh
$ dms-companion libreoffice-icons list
breeze
breeze_dark
colibre
colibre_dark
sukapura
sukapura_dark
yaru
```

Use any printed name as `family`. Custom names are also accepted; no validation
against a fixed list is performed.

### `libreoffice-icons apply`

Reads the current DMS mode and selected icon family, then patches the active
user profile atomically:

- `SymbolStyle` under `org.openoffice.Office.Common/Misc` gets the configured
  style, or its `_dark` variant when that style is installed.
- `ApplicationAppearance` under `org.openoffice.Office.Common/Appearance`
  becomes `1` for light or `2` for dark.
- `CurrentColorScheme` under `org.openoffice.Office.UI/ColorScheme` becomes
  `COLOR_SCHEME_LIBREOFFICE_LIGHT` or `COLOR_SCHEME_LIBREOFFICE_DARK`.

Explicit light/dark values are used instead of `Automatic`, because a static
GTK settings file can report light while DMS is dark. UI colors in the selected
scheme are written explicitly too, since the built-in schemes leave them
automatic. They come from `~/.local/share/color-schemes/DankMatugen.colors`:
window, view, button, selection, header, and inactive roles map to the
LibreOffice palette; missing keys keep the built-in light/dark defaults.
Document paper, font color, and boundaries stay constant. LibreOffice 25.2 and
newer read `Light` and `Dark` color properties;
the companion writes those alongside `Color` so the same profile works with
older releases. `LibreOfficeTheme=1` enables theme colors and
`UseOnlyWhiteDocBackground=true` keeps the paper white in both modes. In dark
mode everything else, including the ruler and the area behind the page, stays
dark.
If LibreOffice is running, all changes are
queued until every `soffice.bin` process exits, so LibreOffice cannot overwrite
the profile on shutdown. `apply` waits up to 60 seconds for that exit; the
daemon keeps waiting in the background.

Native LibreOffice is supported; Flatpak LibreOffice is not. LibreOffice and the
icon theme for the chosen family are optional: when `soffice` is not found, the
command prints `LibreOffice not installed; skipped`, writes no state, and exits
with status 1. Close and reopen LibreOffice after a switch so the new appearance
is rendered.

### `libreoffice-icons daemon`

Applies the current icon style, appearance, and color scheme once, then watches
the freedesktop Settings portal for `color-scheme` changes. It also checks every
five seconds so a queued change lands shortly after LibreOffice exits or the
family config changes. Repeated signals for an already applied
`mode:style:theme-v5:<palette fingerprint>` state are ignored, but the profile
itself is revalidated:
if LibreOffice drops `Light`/`Dark` values while rewriting
`registrymodifications.xcu`, the daemon reapplies them after it exits.

### LibreOffice icon family

Set `family` in `$XDG_CONFIG_HOME/dms-companion/libreoffice-icons.conf`, or
`~/.config/dms-companion/libreoffice-icons.conf` when `XDG_CONFIG_HOME` is
unset. Values are case-insensitive and not restricted to a fixed list:

```sh
$ dms-companion libreoffice-icons list
$ mkdir -p ~/.config/dms-companion
$ printf '%s\n' 'family=sukapura' > ~/.config/dms-companion/libreoffice-icons.conf
$ dms-companion libreoffice-icons apply
```

Light mode uses the configured style as-is. Dark mode prefers `<family>_dark`
when that style is installed; otherwise it keeps the configured style. SVG
families such as `breeze_svg` prefer `breeze_dark_svg`. Explicit dark names like
`yaru_dark` are used unchanged. A missing file or empty value defaults to
`papirus`; any other value is used verbatim, with no fallback to a built-in
family. Install the matching LibreOffice icon theme package for the chosen
family. The running daemon picks up config changes within five seconds.

### `kitty apply`

Refreshes the mtime of `$XDG_CONFIG_HOME/kitty/kitty.conf` (default
`~/.config/kitty/kitty.conf`) so Kitty reloads it and picks up the current
DMS-generated `dank-theme.conf` and `dank-tabs.conf`. No file content is
changed.

### `kitty daemon`

Watches `$XDG_CONFIG_HOME/kitty/dank-theme.conf` once per second. When DMS
rewrites that file, the daemon refreshes `kitty.conf` through the same path as
`kitty apply`. Kitty's own config watcher only tracks top-level config files,
so the included DMS files would otherwise stay invisible until an unrelated
reload. If `dark-theme.auto.conf` or `light-theme.auto.conf` exist, the daemon
warns that they override DMS colors; remove those native auto themes from
Chezmoi. Restart Kitty once after removal: a running instance keeps the old
auto theme in memory.

### `kvantum apply`

Reads the current DMS mode and writes `$XDG_CONFIG_HOME/Kvantum/kvantum.kvconfig`
(default `~/.config/Kvantum/kvantum.kvconfig`). Light selects
`DmsGnomishLight`; dark selects `DmsGnomish`. When DMS IPC is unavailable, the
mode is inferred from the `[Colors:Window] BackgroundNormal` value in
`~/.local/share/color-schemes/DankMatugen.colors`. An unchanged selection is not
rewritten.

Both theme directories must exist under `~/.config/Kvantum/`; this command only
selects a theme and does not install theme assets. Qt apps pick up the new
selection on launch. Kvantum Manager may need to be reopened.

### `kvantum daemon`

Applies the current selection once, then checks the generated
`DankMatugen.colors` file once per second. When DMS rewrites it, the daemon
re-resolves the mode through DMS IPC (or the color scheme fallback) and updates
`kvantum.kvconfig` only when the selected theme changes. This keeps the palette
driven by DMS while switching between the matching light and dark SVG themes.

### `bluetooth apply-saved`

Finds the newest `/home/*/.local/state/bluetooth/power`, waits until BlueZ can
report adapter power, then applies its `true` or `false` value with up to five
retries. With no state file it exits 0 without changes. This command is meant
for the root system unit and runs before the greeter, not after login.

### `bluetooth toggle`

Reads current power from the lowest-numbered `hciN` adapter (or the saved state
when no adapter exists), flips it, and writes the verified result. `pkexec` is
used only for rfkill work; after an unblock it waits up to 15 seconds for an
adapter. With no adapter, powering off saves `false` and exits 0; powering on
exits 1.

### `bluetooth daemon`

Waits for any `hciN` adapter, replays the saved state, then monitors BlueZ
`Powered` changes made by DMS, Blueman, or `bluetoothctl` and records them.
Synthetic changes are ignored for five seconds after daemon startup, suspend or
resume signals, and adapter add/remove events; the saved state is re-applied
instead of being replaced by BlueZ auto power-on.

### `bluetooth root-fix`

One-time root setup. It masks `systemd-rfkill.socket` and
`systemd-rfkill.service`, sets `AutoEnable=false` in
`/etc/bluetooth/main.conf`, restarts Bluetooth, and clears saved rfkill
blocks. The early systemd unit still restores the saved power at boot, so
auto-enabling the adapter is unnecessary and would override an off preference
after resume. Run it once; it prompts through `pkexec`.

### `panel status|reload|enable|disable|fullscreen|delay|target|reveal-corners|reveal-corner-size|reveal-ignore|suppress`

Panel configuration lives in `$XDG_CONFIG_HOME/dms-companion/panel.conf`:
`autohide`, `fullscreen_only`, `reveal_delay`, `selector`, and `value`. `status`
prints those values plus the selected DMS bar status and corner reveal fields. `enable`,
`disable`, `fullscreen`, `delay`, `target`, and `reload` save and apply changes.
`reveal-corners on|off|status` toggles corner-only hover reveal and
`reveal-corner-size <px>` (24-1200) sets the corner zone width; both patch
`revealCornersOnly`/`revealCornerSize` into the bar config and only take effect
on a DMS shell patched to honor them (stock DMS ignores the fields).
`reveal-ignore <ids|clear|status>` writes `revealIgnoreApps`, a comma-separated
list of app id substrings; while a matching window covers the screen (e.g. VM fullscreen) the bar hides completely with no input, and windowed matches keep the panel visible.
`suppress on|off|toggle|status` writes `revealSuppressed`, a manual override that fully hides the bar regardless of the focused app — handy as a keybind while a VM is fullscreen.

### `shell status|apply|restore`

The corner-reveal and per-app ignore features (plus the plain keycap style)
require a patched DMS shell. `shell apply` rebuilds the overlay at
`$XDG_DATA_HOME/dms-shell/companion`: every upstream file is symlinked except the
bundled patch targets (`Modules/DBar/DBarBody.qml`, `Common/KeyUtils.js`),
which are refreshed from `/usr/share/quickshell/dms` and patched with the
`.patch` files shipped in `share/dms-companion/shell/`. It also writes a
`dms.service.d/dms-companion-shell.conf` drop-in pointing `DMS_SHELL_DIR` at the
overlay and try-restarts `dms.service`. `shell status` reports each patch state
(`patched`, `stock`, `unpatched`, `missing`) plus the `DMS_SHELL_DIR` env.
`shell restore` turns the patched files back into upstream symlinks. Run
`shell apply` again after DMS updates — if a patch no longer applies, the
bundled patch needs a rebase.

When `$XDG_CONFIG_HOME/dms/settings.json` exists, the matching DMS bar config is
patched atomically with `jq` (a `.bak` copy is kept): `autoHide`,
`autoHideDelay`, and `hideOnFullscreen` are set so DMS/QuickShell owns the actual
reveal-on-hover logic during fullscreen. Without that file, the CLI falls back
to `dms ipc call bar autoHide|manualHide`. No cursor polling or per-hover command
runs from the CLI or daemons.

## GUI control plane

`dms-companion-gui` is a separate Qt 6 / QML Material application. It is not
part of the default `make` target and the headless CLI package has no Qt
dependency. The GUI ships in five languages (Indonesian, English, Spanish,
Japanese, Chinese) and provides:

- an **Overview** page with DMS mode/version, LibreOffice family, Bluetooth
  power, and a quick component checklist;
- an **Actions** page that runs service start/stop/reload controls and the
  Bluetooth power toggle through `systemctl --user` and `dms-companion`;
- a **Splash** page that edits companion-owned prefs in
  `~/.config/dms-companion-gui/prefs.conf`, previews with real Quickshell
  without rewriting the shell source, and can copy values from the detected
  splash;
- a **Panel** page for autohide mode, reveal delay, target selector, corner reveal, and per-app reveal ignore;
- **Shortcuts** and **Inputs** pages that edit DMS keybinds
  (`open`, `refresh`, `apply`, `bluetooth`) and per-compositor workspace binds
  with a `.bak` copy and validation. The Inputs page detects the session
  compositor and lists all supported providers — Niri, Sway, Hyprland,
  MangoWC, Scroll and Miracle WM — marking the active one; bind writing is
  available for Niri, Hyprland and MangoWC through `dms keybinds`, while
  Sway, Scroll and Miracle WM are shown read-only;
- a **LibreOffice** page for the icon family plus the daemon service toggle;
- a **Status** page with live service states, installed-component versions,
  and a persistent command log (`~/.local/state/dms-companion-gui/commands.log`)
  that can be copied for reports.

Form pages stage edits as drafts and only write when **Save** is clicked; every
save reports a success/failure toast, and validation results toast as well.

The GUI:

- reads the active Quickshell splash config at
  `~/.config/quickshell/dms-splash/shell.qml` (override with
  `DMS_COMPANION_SPLASH_SHELL`), bootstraps it from packaged defaults when
  missing, edits companion-owned prefs in
  `~/.config/dms-companion-gui/prefs.conf`, and previews without rewriting the
  shell source;
- syncs detected splash values (colors, font, logo, title, layout, version
  flag) into `prefs.conf` whenever the detected shell file changes, so the
  companion preview matches the running splash 1:1;
- edits `open`, `refresh`, `apply`, and `bluetooth` shortcuts as DMS Niri
  keybinds through `dms keybinds set niri` (no GUI-only shortcut file);
- uses frameless DMS-style window controls with maximize/restore and close;
- edits workspace binds through `dms keybinds` for the detected compositor
  (Niri `binds.kdl`, Hyprland Lua binds, MangoWC `binds.conf`), with a `.bak`
  copy and validation;
- edits the LibreOffice icon family and runs headless `dms-companion` commands;
- toggles panel autohide, reveal delay, target, and reveal rules through `dms-companion panel`;
- caches the resolved DMS theme in `~/.config/dms-companion-gui/theme.conf` so
  the window opens with the correct palette instead of a dark flash, and tints
  the launcher icon to the active DMS accent color under
  `~/.local/share/icons/hicolor/`.

The desktop launcher is named `Companion` only. The compositor remains the
source of truth for workspace binds. The GUI never writes
`kvantum.kvconfig` or companion state files, and never replaces DMS's own
hover/reveal renderer. The installed GUI package ships a borderless launcher
icon adapted from the Dux Shell mark; at runtime the GUI writes accent-tinted
user-level overrides under `~/.local/share/icons/hicolor/` so the launcher
follows the active DMS primary color. The icon's upstream notice is installed
as `ICON-NOTICE.md`. Dux Labs is not affiliated with this project.

The splash is rendered by Quickshell, not by the GUI process. The GUI reads the
actual Quickshell splash config and only writes the shell when it is missing;
saved splash choices stay in `~/.config/dms-companion-gui/prefs.conf`. On first
run it also creates and enables `~/.config/systemd/user/dms-splash.service` when
that unit is absent (and re-enables it on every start so the splash stays
enabled). Whenever the detected shell file changes, the GUI copies its visual
values into `prefs.conf` — guarded by a `detectedStamp` mtime marker so later
GUI edits are not overwritten — which keeps the companion splash and the
detected splash identical. Splash prefs support four layouts (`center`,
`top`, `bottom`, `brand`), three spinner styles (`arc`, `dots`, `pulse`), an
indicator color that tints both spinner and progress bar, title/message text,
font, background/text colors, logo with separate main and footer sizes, and a
version footer flag. Preview copies the shell to a temporary directory, patches
only the copy with current prefs, shortens its fallback interval, disables its
ready-exit, then runs `quickshell -p <temp>/shell.qml`. The optional
`dms-companion-gui-splash` subpackage installs a generic `dms-splash.service`
with the configured `ConditionHost`, `Before=dms.service`, and
`WantedBy=graphical-session.target`. `DMS_SPLASH_HOST` accepts a hostname or
shell-style glob, optionally negated with `!`; it is baked into the unit during
packaging, not read from the GUI.

## systemd units

The system oneshot runs as root before `greetd.service` and
`display-manager.service`, after `bluetooth.service`. RPM preset scriptlets
enable it automatically. On Arch, enable it manually:

```sh
$ sudo systemctl enable dms-companion-bluetooth-early.service
```

User daemons start after login:

```sh
$ systemctl --user daemon-reload
$ systemctl --user enable --now dms-companion-icons.service
$ systemctl --user enable --now dms-companion-papirus-icons.service
$ systemctl --user enable --now dms-companion-libreoffice-icons.service
$ systemctl --user enable --now dms-companion-kitty.service
$ systemctl --user enable --now dms-companion-kvantum.service
$ systemctl --user enable --now dms-companion-bluetooth.service
```

`dms-companion-icons.service`, `dms-companion-papirus-icons.service`,
`dms-companion-libreoffice-icons.service`, `dms-companion-kitty.service`, and
`dms-companion-kvantum.service` restart always;
`dms-companion-bluetooth.service` restarts on failure. Package
scriptlets enable user-unit installation/removal on RPM systems. Arch users
enable user units manually after install.

## Migration from the legacy scripts

Replace the absolute paths in Niri binds and drop-in units:

| Old script in `~/.local/bin` | Replacement |
| --- | --- |
| `niri-cycle-workspace.sh` | `dms-companion workspace next\|prev` |
| `papirus-flatpak.sh` | `dms-companion flatpak-icons apply` |
| `dms-flatpak-icons.sh` | `dms-companion flatpak-icons daemon` |
| Papirus icon palette sync daemon | `dms-companion papirus-icons daemon` |
| `sync-kvantum-mode.sh` + `dms-kvantum-mode.path` | `dms-companion kvantum daemon` |
| `bluetooth-state.sh` | `dms-companion bluetooth daemon` |
| `bluetooth-toggle.sh` | `dms-companion bluetooth toggle` |
| `bluetooth-root-fix.sh` | `dms-companion bluetooth root-fix` |

Then disable the old services:

```sh
$ systemctl --user disable --now dms-flatpak-icons.service bluetooth-state.service dms-kvantum-mode.path
```

Installation does not edit your Niri or DMS config and does not delete the old
scripts. Rollback is a bind-path change plus re-enabling the old units.

## State files

| Path | Contents |
| --- | --- |
| `$XDG_STATE_HOME/dms-flatpak-icons` or `~/.local/state/dms-flatpak-icons` | last applied `mode:theme` pair |
| `$XDG_STATE_HOME/dms-papirus-icons` or `~/.local/state/dms-papirus-icons` | generated theme names and palette fingerprints |
| `$XDG_STATE_HOME/dms-libreoffice-icons` or `~/.local/state/dms-libreoffice-icons` | last applied `mode:style:theme-v5:<palette fingerprint>` state |
| `$XDG_STATE_HOME/dms-libreoffice-icons.pending` or `~/.local/state/dms-libreoffice-icons.pending` | icon/theme change waiting for LibreOffice to exit |
| `$XDG_STATE_HOME/bluetooth/power` or `~/.local/state/bluetooth/power` | `true` or `false` |

Paths match the legacy scripts, so existing state is preserved. The pre-greeter
unit reads the newest regular `power` file directly under `/home/*/.local/state`,
so the last actively used account wins. Use `dms-companion flatpak-icons apply`
after installing a new Flatpak app even if the cache is unchanged.

The optional LibreOffice family config lives at
`$XDG_CONFIG_HOME/dms-companion/libreoffice-icons.conf` (or
`~/.config/dms-companion/libreoffice-icons.conf`). Installation and removal do
not create or delete it.

Panel settings live at `$XDG_CONFIG_HOME/dms-companion/panel.conf`. GUI
shortcuts are DMS keybinds in Niri's `~/.config/niri/dms/binds.kdl`; the GUI
does not use a private shortcuts file. Splash choices live in
`$XDG_CONFIG_HOME/dms-companion-gui/prefs.conf`; the Quickshell shell is read
from the active config and is only created when missing. The resolved GUI
theme cache lives at `$XDG_CONFIG_HOME/dms-companion-gui/theme.conf`, and the
persistent GUI command log lives at
`$XDG_STATE_HOME/dms-companion-gui/commands.log` (default
`~/.local/state/dms-companion-gui/commands.log`). Launcher icon overrides
tinted to the DMS accent are written under `~/.local/share/icons/hicolor/`.

## Packaging

### Fedora / RPM

```sh
$ make dist
$ cp dms-companion-0.1.0.tar.gz ~/rpmbuild/SOURCES/
$ cp packaging/dms-companion.spec ~/rpmbuild/SPECS/
$ rpmbuild -ba ~/rpmbuild/SPECS/dms-companion.spec
$ sudo dnf install ~/rpmbuild/RPMS/$(uname -m)/dms-companion-0.1.0-68.fc*.$(uname -m).rpm
```

The RPM spec enables the GUI and splash subpackages by default. Pass
`--without gui` for a CLI-only build:

```sh
$ rpmbuild -ba ~/rpmbuild/SPECS/dms-companion.spec
$ rpmbuild -ba --without gui ~/rpmbuild/SPECS/dms-companion.spec
```

DMS and Quickshell package names differ across repos. The spec defaults to
`dms_provider=dms` and `quickshell_provider=quickshell`, matching this system's
Copr packages. Other repos can override them:

```sh
$ rpmbuild -ba --with gui \
    --define 'dms_provider dux-shell' \
    --define 'quickshell_provider quickshell-git' \
    --define 'dms_splash_host *MyHost*' \
    ~/rpmbuild/SPECS/dms-companion.spec
```

`dms_splash_host` defaults to `!*`, which matches no hostname. Set it to the
host or glob that should render the splash. The spec declares
`ExclusiveArch: x86_64 aarch64`, and the PKGBUILD uses the
same two architectures. Published artifacts come from the
[`anifyuliansyah/dms-companion`](https://copr.fedorainfracloud.org/coprs/anifyuliansyah/dms-companion/)
Copr project. This workspace does not cross-compile aarch64 packages locally.

### Arch Linux

```sh
$ make dist
```

Put `dms-companion-0.1.0.tar.gz` next to `packaging/PKGBUILD`, then:

```sh
$ sha256sum dms-companion-0.1.0.tar.gz   # fill sha256sums in the PKGBUILD
$ cp packaging/PKGBUILD .
$ makepkg -si
```

The PKGBUILD builds all three packages. Its DMS and Quickshell dependency names
default to `dms` and `quickshell`, and the splash host defaults to `!*`; AUR or
downstream maintainers can override them without editing the file:

```sh
$ _dms_provider=dux-shell _quickshell_provider=quickshell-git \
    _dms_splash_host='*MyHost*' makepkg -si
```

`sha256sums` is intentionally `SKIP` for local tarball builds. Set the real
hash before publishing to the AUR.

## Documentation

- `man/dms-companion.1` — installed man page
- `docs/en/USAGE.md` — English usage and troubleshooting guide
- `docs/id/PANDUAN.md` — Indonesian usage and troubleshooting guide

Render the man page without installing:

```sh
$ man ./man/dms-companion.1
```

## Design notes

The program is written in C and orchestrates existing desktop tools through
`execvp`. It does not implement its own D-Bus, JSON, or Flatpak client. That
keeps the binary small and delegates protocol handling to `gdbus`, `jq`, and
`flatpak`, which are already present on the target desktops.

Pure decision logic lives in `src/core.c` and is unit-tested separately from
process spawning. That includes LibreOffice variant mapping, explicit
light/dark appearance mapping, and atomic XCU property patching. External
command paths are covered by small shell smoke tests with stubbed `niri`,
`dms`, `soffice`, and `gdbus`.

The Qt/QML GUI is a separate binary with its own `make gui` target. It calls the
headless CLI through `QProcess`; it does not link `src/core.c`, write state, or
draw the splash. Splash rendering and panel hover/reveal stay in Quickshell and
DMS. The splash unit is host-guarded by a build-time pattern, and the GUI
packages require both provider packages, with overridable names.

## Safety notes

`bluetooth root-fix` changes system Bluetooth configuration and masks systemd
rfkill units. It requires root via `pkexec` and should be run once, only when
the adapter is being re-blocked after reboot. All other commands run as the
normal user. They write under `XDG_STATE_HOME`; `libreoffice-icons` also writes
`SymbolStyle`, `ApplicationAppearance`, `CurrentColorScheme`, and
`UseOnlyWhiteDocBackground` in the active LibreOffice user profile when
LibreOffice is closed.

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
