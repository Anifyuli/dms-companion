# Usage guide (English)

`dms-companion` is a single C executable used alongside DMS on a supported
compositor session. Workspace cycling auto-detects Niri (tested), Hyprland,
Sway, Scroll, Miracle WM and MangoWC (implemented but untested). It handles
eight small jobs that DMS or the compositor do not cover by themselves:
workspace wrap-around, Flatpak icon-theme mirroring, Papirus folder-icon
recoloring from the DMS palette, configurable LibreOffice icon and theme sync,
Kitty color reloads, Kvantum theme switching, Bluetooth power-state persistence,
and headless panel autohide configuration.
An optional Qt/QML Material GUI acts only as a control plane over the CLI.

For the project overview, packaging commands, and safety notes, see the
[README](../../README.md). This guide focuses on day-to-day operation.

Commands use `$` for a normal-user shell; root actions go through `sudo`.

## Install

<p>
  <img src="https://cdn.simpleicons.org/fedora/51A2DA" alt="Fedora" height="24" />
  <img src="https://docs.fedoraproject.org/en-US/epel/_images/epel-logo.svg" alt="EPEL" height="24" />
  <img src="https://cdn.simpleicons.org/opensuse/73BA25" alt="openSUSE" height="24" />
  <img src="https://cdn.simpleicons.org/debian/A81D33" alt="Debian" height="24" />
  <img src="https://cdn.simpleicons.org/ubuntu/E95420" alt="Ubuntu" height="24" />
</p>

**Fedora / EPEL 10 (Copr)** — Fedora 43/44/45 and EPEL 10, `x86_64`/`aarch64`:

```sh
$ sudo dnf install 'dnf-command(copr)'
$ sudo dnf copr enable anifyuliansyah/dms-companion
$ sudo dnf install dms-companion
```

On EPEL 10, install `epel-release` first.

**openSUSE (OBS)** — Tumbleweed, Slowroll, Leap 16.1:

```sh
$ sudo zypper ar -f \
    https://download.opensuse.org/repositories/home:/shukaku/openSUSE_Tumbleweed/home:shukaku.repo
$ sudo zypper --gpg-auto-import-keys refresh
$ sudo zypper install dms-companion
```

Swap `openSUSE_Tumbleweed` for `openSUSE_Slowroll` or `16.1` as needed.

**Debian / Ubuntu (OBS)** — Debian 13/Testing/Unstable, xUbuntu 26.04/26.10,
`amd64`:

```sh
$ sudo install -d /etc/apt/keyrings
$ curl -fsSL "https://download.opensuse.org/repositories/home:/shukaku/Debian_13/Release.key" \
    | gpg --dearmor | sudo tee /etc/apt/keyrings/home_shukaku.gpg > /dev/null
$ echo "deb [signed-by=/etc/apt/keyrings/home_shukaku.gpg arch=amd64] https://download.opensuse.org/repositories/home:/shukaku/Debian_13/ ./" \
    | sudo tee /etc/apt/sources.list.d/home-shukaku.list
$ sudo apt update
$ sudo apt install dms-companion
```

Swap `Debian_13` for the matching repository name.

After install, add workspace binds for your compositor (the Niri example is
below), enable the user daemons, and reboot
once so the pre-greeter Bluetooth unit applies the saved power state.

## Command map

| Need | Command |
| --- | --- |
| Show descriptive command help | `dms-companion --help` |
| Focus next workspace with wrap-around | `dms-companion workspace next` |
| Focus previous workspace with wrap-around | `dms-companion workspace prev` |
| Force icon-theme sync now | `dms-companion flatpak-icons apply` |
| Run the Flatpak icon watcher in the foreground | `dms-companion flatpak-icons daemon` |
| Rebuild Papirus folder themes from the DMS palette now | `dms-companion papirus-icons apply` |
| Run the Papirus palette watcher | `dms-companion papirus-icons daemon` |
| List installed LibreOffice icon styles | `dms-companion libreoffice-icons list` |
| Apply configured LibreOffice icons and theme now | `dms-companion libreoffice-icons apply` |
| Run the LibreOffice icon and theme watcher | `dms-companion libreoffice-icons daemon` |
| Refresh kitty.conf so DMS colors reload now | `dms-companion kitty apply` |
| Run the Kitty config watcher | `dms-companion kitty daemon` |
| Select the Kvantum theme matching DMS mode now | `dms-companion kvantum apply` |
| Run the Kvantum theme watcher | `dms-companion kvantum daemon` |
| Refresh your dms-greeter theme slot once | `dms-companion greeter sync` |
| Run the greeter theme watcher | `dms-companion greeter daemon` |
| Apply newest saved Bluetooth power before the greeter | `dms-companion bluetooth apply-saved` |
| Toggle Bluetooth power and save it | `dms-companion bluetooth toggle` |
| Run the Bluetooth state watcher | `dms-companion bluetooth daemon` |
| Apply the one-time Bluetooth boot fix | `dms-companion bluetooth root-fix` |
| Inspect panel autohide config and DMS bar status | `dms-companion panel status` |
| Save and re-apply panel autohide settings | `dms-companion panel reload\|enable\|disable\|fullscreen\|delay\|target\|reveal-corners\|reveal-corner-size\|reveal-ignore\|suppress` |
| Inspect/rebuild the patched DMS shell overlay | `dms-companion shell status\|apply\|restore` |

## Shell completion

Installed packages include completion for Bash, Zsh, and Fish. It covers the
top-level subcommands and their actions, including `papirus-icons apply`,
`libreoffice-icons list`, `kitty daemon`, `kvantum daemon`,
`bluetooth root-fix`, and `panel status`.

| Shell | Installed path |
| --- | --- |
| Bash | `/usr/share/bash-completion/completions/dms-companion` |
| Zsh | `/usr/share/zsh/site-functions/_dms-companion` |
| Fish | `/usr/share/fish/vendor_completions.d/dms-companion.fish` |

Bash and Fish load these paths automatically. Zsh needs
`/usr/share/zsh/site-functions` in `fpath` before `compinit`. The source files
are in the repository under `completions/`.

## Niri keybindings

Replace the old absolute script paths in `~/.config/niri/dms/binds.kdl`:

```kdl
Mod+Page_Down { spawn "dms-companion" "workspace" "next"; }
Mod+Page_Up    { spawn "dms-companion" "workspace" "prev"; }
Mod+U          { spawn "dms-companion" "workspace" "next"; }
Mod+I          { spawn "dms-companion" "workspace" "prev"; }

Mod+WheelScrollDown cooldown-ms=150 { spawn "dms-companion" "workspace" "next"; }
Mod+WheelScrollUp   cooldown-ms=150 { spawn "dms-companion" "workspace" "prev"; }
```

Reload Niri after editing the config.

## System unit and user daemons

`dms-companion-bluetooth-early.service` is a root oneshot ordered after
`bluetooth.service` and before `greetd.service`/`display-manager.service`. It
runs `dms-companion bluetooth apply-saved`, so the newest saved power value is
applied before the greeter appears. RPM enables it through a preset; on Arch:

```sh
$ sudo systemctl enable dms-companion-bluetooth-early.service
```

Check it with:

```sh
$ systemctl status dms-companion-bluetooth-early.service
$ journalctl -u dms-companion-bluetooth-early.service
```

Enable the user units after installation:

```sh
$ systemctl --user daemon-reload
$ systemctl --user enable --now dms-companion-icons.service
$ systemctl --user enable --now dms-companion-papirus-icons.service
$ systemctl --user enable --now dms-companion-libreoffice-icons.service
$ systemctl --user enable --now dms-companion-kitty.service
$ systemctl --user enable --now dms-companion-kvantum.service
$ systemctl --user enable --now dms-companion-greeter.service
$ systemctl --user enable --now dms-companion-bluetooth.service
```

Check status and logs:

```sh
$ systemctl --user status dms-companion-icons.service
$ systemctl --user status dms-companion-papirus-icons.service
$ systemctl --user status dms-companion-libreoffice-icons.service
$ systemctl --user status dms-companion-kitty.service
$ systemctl --user status dms-companion-kvantum.service
$ systemctl --user status dms-companion-greeter.service
$ systemctl --user status dms-companion-bluetooth.service
$ journalctl --user -u dms-companion-icons.service -f
$ journalctl --user -u dms-companion-papirus-icons.service -f
$ journalctl --user -u dms-companion-libreoffice-icons.service -f
$ journalctl --user -u dms-companion-kitty.service -f
$ journalctl --user -u dms-companion-kvantum.service -f
$ journalctl --user -u dms-companion-greeter.service -f
$ journalctl --user -u dms-companion-bluetooth.service -f
```

`dms-companion-icons.service`, `dms-companion-papirus-icons.service`,
`dms-companion-libreoffice-icons.service`, `dms-companion-kitty.service`,
`dms-companion-kvantum.service`, and `dms-companion-greeter.service` restart
always. `dms-companion-bluetooth.service` restarts only on failure. All seven
are `WantedBy=default.target`.

## How icon synchronization works

1. `dms ipc call theme getMode` determines `light` or `dark`.
2. `dms ipc call settings get iconThemeDark|iconThemeLight` resolves the theme.
3. Flatpak applications are listed with `flatpak list --app --columns=application`.
4. Each application gets `gsettings set org.gnome.desktop.interface icon-theme THEME`
   through `flatpak run --command=gsettings`.
5. The `mode:theme` pair is cached in `$XDG_STATE_HOME/dms-flatpak-icons`.

The daemon watches `org.freedesktop.portal.Settings.SettingChanged` for
`org.gnome.desktop.interface color-scheme`. It ignores repeated signals for a
mode already applied and skips `"System Default"`.

New Flatpak apps do not inherit the cached result. Run
`dms-companion flatpak-icons apply` after installing one.

## How Papirus icon recoloring works

1. The generator reads the active palette from
   `~/.local/share/color-schemes/DankMatugenDark.colors` and
   `DankMatugenLight.colors`, falling back to `DankMatugen.colors`.
2. Every SVG icon is hue-rotated toward the DMS accent color while preserving
   saturation and lightness, so applications, devices, mimetypes, and places
   all follow the palette. Neutral colors are left untouched.
3. Folder and `user-*` icons get a dedicated treatment: the selection
   background and alternate colors become the folder body and edge (lighter
   color becomes the body), and the selection foreground becomes the glyph.
4. Themes are written as `Papirus-Dark-DMS`, `Papirus-Light-DMS`, and a shared
   base `Papirus-DMS` under `~/.local/share/icons`. Papirus directory symlinks
   are preserved; links escaping into the base `Papirus` theme are rewritten
   to `Papirus-DMS` (the light theme materializes its `places` dirs so light
   folder shades stay correct).
5. The generated theme names and palette fingerprints are cached in
   `$XDG_STATE_HOME/dms-papirus-icons`.

`papirus-icons apply` always regenerates all themes and clears the KDE icon
cache. `papirus-icons daemon` checks both palette files every second, rebuilds
when a fingerprint changes, retries missing targets every 30 seconds, and
forces a Flatpak icon sync after a successful rebuild.

The default suffix is `-DMS`. If `iconThemeDark`/`iconThemeLight` in DMS still
points to the legacy ``-DMS` names, the daemon updates the setting to the
generated names automatically. Override `DMS_PAPIRUS_SOURCE_ROOT`,
`DMS_PAPIRUS_ICON_ROOT` (or `PAPIRUS_GRUVBOX_ICON_ROOT`), and
`DMS_PAPIRUS_SUFFIX` when another source or output tree is needed.

## How LibreOffice icon and theme synchronization works

1. `dms ipc call theme getMode` determines `light` or `dark`.
2. The optional family config selects any LibreOffice icon style, discovered
   with `libreoffice-icons list` or set manually.
3. Light uses the configured style; dark prefers its `_dark` variant when that
   style is installed, otherwise it keeps the configured style.
4. Appearance is set explicitly: `ApplicationAppearance` is `1` for light or
   `2` for dark, and `CurrentColorScheme` is
   `COLOR_SCHEME_LIBREOFFICE_LIGHT` or `COLOR_SCHEME_LIBREOFFICE_DARK`.
   Explicit UI colors are written into the selected scheme because built-in
   schemes leave them automatic and can inherit a light GTK theme. The document
   colors stay white and `UseOnlyWhiteDocBackground` is enabled in both modes.
   In dark mode everything else, including the ruler and the area behind the
   page, stays dark.
5. UI colors come from
   `~/.local/share/color-schemes/DankMatugen.colors`. Window, view, button,
   selection, header, and inactive roles map to the LibreOffice palette;
   missing keys keep the built-in light/dark defaults. Document paper, font
   color, and boundaries stay constant.
6. The companion scans `/proc` for `soffice.bin`.
7. With LibreOffice closed, it atomically replaces `SymbolStyle`,
   `ApplicationAppearance`, `CurrentColorScheme`,
   `UseOnlyWhiteDocBackground`, and the scheme colors in
   `$XDG_CONFIG_HOME/libreoffice/4/user/registrymodifications.xcu`, or
   `~/.config/libreoffice/4/user/registrymodifications.xcu` when
   `XDG_CONFIG_HOME` is unset.
8. With LibreOffice running, it writes
   `$XDG_STATE_HOME/dms-libreoffice-icons.pending` and retries after exit, so
   LibreOffice cannot overwrite the profile on shutdown.
9. The applied `mode:style:theme-v5:<palette fingerprint>` state is cached in
   `$XDG_STATE_HOME/dms-libreoffice-icons`, so palette edits reapply colors
   without a mode change.
10. The daemon revalidates the profile every five seconds. If LibreOffice drops
   `Light`/`Dark` values when it rewrites `registrymodifications.xcu`, they are
   reapplied after it exits.

### Choosing the icon family

List what the system actually provides, then write the chosen style into
`$XDG_CONFIG_HOME/dms-companion/libreoffice-icons.conf`, or
`~/.config/dms-companion/libreoffice-icons.conf` when `XDG_CONFIG_HOME` is
unset:

```sh
$ dms-companion libreoffice-icons list
$ mkdir -p ~/.config/dms-companion
$ printf '%s\n' 'family=sukapura' > ~/.config/dms-companion/libreoffice-icons.conf
$ dms-companion libreoffice-icons apply
```

The list is read from `images_*.zip` in the active LibreOffice share/config
directory. Values are case-insensitive and are not checked against a fixed
list. Light mode uses the configured style. Dark mode prefers `<family>_dark`
when installed, or `<base>_dark_svg` for SVG families; otherwise it keeps the
configured style. Explicit dark names work unchanged. A missing file or empty
value defaults to `papirus`; any other value is used verbatim. The daemon
re-reads the file every five seconds. Install the matching LibreOffice icon
theme package for the selected family.

LibreOffice's built-in `Automatic` mode only knows its own hardcoded light/dark
pairs. It does not switch Papirus variants because that icon theme has no
light/dark metadata recognized by LibreOffice. Its appearance detection can
also stay light when DMS is dark, for example when a static GTK settings file
still says `gtk-application-prefer-dark-theme=false`. This companion writes
explicit light/dark values instead of relying on that detection. Native
LibreOffice is supported; Flatpak LibreOffice is not.

If `soffice` is not on `PATH`, the command prints `LibreOffice not installed;
skipped`, writes no state, and exits with status 1. LibreOffice and the selected
icon theme package are optional dependencies. Close and reopen LibreOffice after
a switch so the new appearance is rendered.

## How Kitty color reloads work

DMS writes `$XDG_CONFIG_HOME/kitty/dank-theme.conf` and `dank-tabs.conf`, which
`kitty.conf` includes. Kitty's own config watcher only tracks top-level config
files, so it does not notice those included files changing. `kitty apply`
refreshes the mtime of `kitty.conf` without editing its contents; Kitty then
reloads the config and reads the current DMS colors.

`kitty daemon` checks `dank-theme.conf` once per second and refreshes
`kitty.conf` whenever DMS rewrites it. If `dark-theme.auto.conf` or
`light-theme.auto.conf` exists, the daemon warns on startup: those Kitty-native
auto themes are applied after config reloads and override DMS colors. Remove
them from Chezmoi so DMS stays the only color authority. Restart Kitty once
after removal: a running instance keeps the old auto theme in memory.

## How Kvantum theme switching works

`kvantum apply` reads `dms ipc call theme getMode`. Light mode selects
`DmsGnomishLight`; dark mode selects `DmsGnomish`. It writes
`$XDG_CONFIG_HOME/Kvantum/kvantum.kvconfig`, or
`~/.config/Kvantum/kvantum.kvconfig` when `XDG_CONFIG_HOME` is unset. If DMS IPC
is unavailable, the mode comes from the `[Colors:Window] BackgroundNormal` value
in `~/.local/share/color-schemes/DankMatugen.colors`: a bright average means
light, otherwise dark. An unchanged theme is not rewritten.

`kvantum daemon` applies the selection once, then checks that generated color
scheme once per second. Every rewrite triggers a fresh mode lookup and updates
the config only if the theme changed. DMS still owns the palette; the companion
only switches between the matching light and dark SVG themes so buttons keep
contrast in both modes.

The two theme directories must already exist. This command does not install
theme assets. Qt applications read the new selection on launch; reopen Kvantum
Manager if it was already running.

## Greeter theme sync

`dms-greeter` (dux-greeter) keeps its own cache under
`/var/cache/dms-greeter/`. The per-user slot `users/<username>/` is what the
greeter actually themes from when you pick your account, and `dms-greeter sync`
links it to your live DMS state — but only when run. `dms-companion greeter`
keeps that slot fresh automatically:

- `greeter sync` runs `dms-greeter sync --profile` once. It needs no root
  privileges when you are in the `greeter` group.
- `greeter daemon` (the `dms-companion-greeter.service` user unit) checks the
  theme inputs every two seconds — `settings.json`, `session.json`,
  `dms-colors.json`, the configured `customThemeFile`, the video wallpaper
  frame directory, and profile image candidates — and re-runs the profile sync
  when any of them changes. Theme, wallpaper, and avatar changes reach the
  login screen without manual syncs.

This only refreshes your per-user slot. The one-time administrator
`dms-greeter sync` (or `install`) still has to run first to create the cache,
greetd config, ACLs, and PAM — and again after system-level changes such as
`authselect` or `dms-greeter --auth`-style PAM updates. If `dms-greeter` is
not installed, the daemon stays idle and starts syncing once it appears.

## Splash data

The Splash page edits companion-owned values in
`$XDG_CONFIG_HOME/dms-companion-gui/prefs.conf` and shows the active Quickshell
shell as the source without rewriting it. If the shell or its user unit is
missing, the GUI bootstraps
them from packaged defaults and enables the unit (re-enabling it on every GUI
start). Whenever the detected shell file changes, the GUI copies its visual
values — colors, font, logo, title, layout, version flag — into `prefs.conf`,
guarded by a `detectedStamp` mtime marker so later GUI edits are not overwritten.
That keeps the companion splash identical to the detected splash. Splash prefs
support four layouts (`center`, `top`, `bottom`, `brand`), three spinner styles
(`arc`, `dots`, `pulse`), an indicator color shared by spinner and progress bar,
logo plus footer logo sizes, and a version footer flag. Saving or resetting
splash values does not rewrite an existing shell. The `+`/`−` stepper on the
Niri binds page changes the Niri workspace cooldown in `binds.kdl`.

## How panel autohide works

Panel settings live in `$XDG_CONFIG_HOME/dms-companion/panel.conf`: `autohide`,
`fullscreen_only`, `reveal_delay`, `selector`, and `value`. Defaults are `true`,
`false`, `150` ms, `index`, and `0`.

```sh
$ dms-companion panel target index 0
$ dms-companion panel delay 300
$ dms-companion panel fullscreen
$ dms-companion panel status
```

Modes map to DMS fields:

| Command | `autoHide` | `hideOnFullscreen` |
| --- | --- | --- |
| `panel enable` | `true` | `true` |
| `panel disable` | `false` | `false` |
| `panel fullscreen` | `false` | `true` |

`enable`, `disable`, `suppress on|off|toggle|status` writes `revealSuppressed`, a manual override that fully hides the bar (no input, no hover reveal) until toggled back. `fullscreen`, `delay`, `target`, and `reload` save the config
and apply it. `reveal-corners on|off|status` and `reveal-corner-size <px>` (24-1200) write
`revealCornersOnly` and `revealCornerSize` into the same bar config; they only
take effect on a DMS shell patched to honor those fields (stock DMS ignores
them). When `$XDG_CONFIG_HOME/dms/settings.json` exists, the matching DMS
bar config is patched atomically with `jq`, keeping a `.bak` copy, and receives
`autoHide`, `autoHideDelay`, and `hideOnFullscreen`. Without that file, the CLI
falls back to `dms ipc call bar autoHide|manualHide`; `fullscreen` uses
`manualHide` because DMS keeps fullscreen hiding in `hideOnFullscreen`.

Hover detection and reveal-on-hover during fullscreen stay in DMS/QuickShell and
the layer shell. The companion does not poll the cursor, issue per-hover reveal
commands, or override fullscreen from userspace.

### Patched shell overlay

Corner reveal, per-app reveal ignore, and the plain keycap style need a
patched DMS shell. `dms-companion shell apply` rebuilds the overlay at
`$XDG_DATA_HOME/dms-shell/companion`: upstream files are symlinked while the
bundled patch targets are refreshed from `/usr/share/quickshell/dms` and
patched. It also writes a `dms.service.d` drop-in for `DMS_SHELL_DIR` and
try-restarts `dms.service`. `shell status` reports per-patch state;
`shell restore` reverts patched files to upstream symlinks. Re-run
`shell apply` after DMS updates — a failed patch means the bundled patch
needs a rebase.

## GUI control plane and splash

The optional `dms-companion-gui` binary is a Qt 6 / QML application with a
Dux-style sidebar, live DMS theme tokens, and Indonesian, English, Spanish,
Japanese, and Chinese labels. It is separate from the headless CLI and provides
seven pages:

- **Overview** — DMS mode and version, LibreOffice family, Bluetooth power, and
  a quick action to preview the splash;
- **Actions** — service start/stop/reload controls plus the Bluetooth power
  toggle;
- **Splash** — the splash editor described above;
- **Panel** — autohide mode, reveal delay, target selector, corner reveal, and per-app reveal ignore;
- **Shortcuts** — the four DMS Niri keybinds;
- **Inputs** — per-compositor workspace binds (Niri, Sway, Hyprland, MangoWC,
  Scroll, Miracle WM; writes via `dms keybinds` for Niri, Hyprland and
  MangoWC) and cooldown;
- **LibreOffice** — icon family and daemon toggle;
- **Status** — live service states, installed-component versions (Quickshell,
  Niri, Kitty, Kvantum, BlueZ, Flatpak, LibreOffice), and a persistent command
  log at `$XDG_STATE_HOME/dms-companion-gui/commands.log` with copy and clear
  buttons.

Form pages stage edits as drafts and only write on **Save**; every save and
validation reports a toast in the GUI language. The resolved DMS theme is cached
in `$XDG_CONFIG_HOME/dms-companion-gui/theme.conf` so the window opens with the
correct palette instead of a dark flash, and the launcher icon is tinted to the
active DMS accent under `~/.local/share/icons/hicolor/`. It never writes
`kvantum.kvconfig` or companion state files. The launcher is named `Companion`
only, and the frameless window uses DMS-style maximize/restore and close
buttons; the sidebar's DMS settings button uses the official Dux mark.

The four GUI shortcuts are DMS Niri keybinds written through
`dms keybinds set niri`: `spawn dms-companion-gui`,
`spawn dms-companion panel reload`, `spawn dms-companion flatpak-icons apply`,
and `spawn dms-companion bluetooth toggle`. There is no GUI-only
`shortcuts.conf`. The active splash shell is read from
`~/.config/quickshell/dms-splash/shell.qml`, optionally overridden by
`DMS_COMPANION_SPLASH_SHELL`. Splash choices go to
`$XDG_CONFIG_HOME/dms-companion-gui/prefs.conf`; an existing shell is not
rewritten. If the shell or its user unit is missing, the GUI copies the
packaged splash into place, creates `~/.config/systemd/user/dms-splash.service`,
and enables it. Workspace binds stay the source of truth in the compositor's
own config (`~/.config/niri/dms/binds.kdl` for Niri); the GUI saves a `.bak`
copy and validates the file.

The GUI packages require DMS and Quickshell. Package names differ across repos,
so the spec defaults to `dms_provider=dms` and
`quickshell_provider=quickshell` and the PKGBUILD uses `_dms_provider` and
`_quickshell_provider`. Fedora packagers can pass `--define`; Arch maintainers
can set the environment variables before `makepkg`.

| Variable | Purpose |
| --- | --- |
| `DMS_COMPANION_BIN` | CLI executable used by the GUI |
| `DMS_COMPANION_SPLASH` | Packaged splash source copied during first-run bootstrap |
| `DMS_COMPANION_SPLASH_CONFIG` | Prefs file injected into a preview shell by the GUI |
| `DMS_COMPANION_SPLASH_SHELL` | Active Quickshell shell read by the GUI |

The `dms-companion-gui-splash` package can install a generic Quickshell splash
and a generated `dms-splash.service`. `DMS_SPLASH_HOST` supplies `ConditionHost`
when the packaged unit is installed. It accepts a hostname or shell-style glob,
optionally negated with `!`. The default `!*` matches no host, so the packaged
unit is inert until a pattern is configured. The splash runs under Quickshell
before `dms.service` and is `WantedBy=graphical-session.target`; the GUI process
never renders it. A unit bootstrapped by the GUI has no `ConditionHost` and is
enabled for the current user; use the packaged subpackage when a host guard is
required. Previews run `quickshell -p` on a temporary copy patched with current
prefs, leaving the active shell untouched.

```sh
$ rpmbuild -ba --with gui --define 'dms_splash_host *MyHost*' \
    ~/rpmbuild/SPECS/dms-companion.spec
$ _dms_splash_host='*MyHost*' makepkg -si
```

## How Bluetooth persistence works

Before the greeter, the root unit calls `apply-saved`. It picks the newest
regular `/home/*/.local/state/bluetooth/power`, waits until BlueZ reports
adapter power, and applies `true` or `false` with up to five retries. This
closes the gap where the adapter followed the previous session's value until a
user logged in.

After login, the Bluetooth user daemon still reads
`$XDG_STATE_HOME/bluetooth/power` and replays the value. It then watches BlueZ
`Powered` changes and writes them back, so toggles from the DMS control center,
Blueman, or `bluetoothctl` survive the next login. Synthetic changes are ignored
for five seconds after daemon startup, suspend or resume signals, and adapter
add/remove events; the saved value is reapplied instead of recording BlueZ auto
power-on as a user toggle. The daemon waits for any `hciN` adapter.

`dms-companion bluetooth toggle` flips power on the lowest-numbered `hciN`
adapter, or uses the saved state when no adapter exists. When enabling power and
rfkill is soft-blocked, it calls `pkexec` to unblock and clear systemd's saved
block, then waits up to 15 seconds for an adapter. With no adapter, powering off
saves `false` and exits 0; powering on exits 1.

`dms-companion bluetooth root-fix` is a one-time root operation. It masks
`systemd-rfkill.socket` and `systemd-rfkill.service`, sets `AutoEnable=false`
in `/etc/bluetooth/main.conf`, restarts Bluetooth, and clears saved rfkill
blocks. The early systemd unit still restores saved power at boot, so
auto-enabling the adapter would only override an off preference after resume.
Only run it if the adapter is blocked again after reboot.

## Migrating from the legacy scripts

Replace the absolute paths in compositor binds and drop-in units:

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

Installation does not edit your compositor or DMS config and does not delete
the old scripts. Rollback is a bind-path change plus re-enabling the old
units.

## State files and rollback

| File | Purpose |
| --- | --- |
| `$XDG_CONFIG_HOME/dms-companion/libreoffice-icons.conf` | Optional LibreOffice icon family |
| `$XDG_CONFIG_HOME/dms-companion/panel.conf` | Panel autohide, fullscreen-only mode, reveal delay, bar selector and value |
| `~/.config/niri/dms/binds.kdl` | DMS keybinds edited by the GUI |
| `~/.config/quickshell/dms-splash/shell.qml` | Active splash shell; only created by the GUI when missing |
| `$XDG_CONFIG_HOME/dms-companion-gui/prefs.conf` | Splash choices edited by the GUI |
| `$XDG_CONFIG_HOME/dms-companion-gui/theme.conf` | Cached DMS theme palette for instant GUI startup |
| `$XDG_STATE_HOME/dms-companion-gui/commands.log` | Persistent GUI command log |
| `$XDG_CONFIG_HOME/Kvantum/kvantum.kvconfig` | Selected Kvantum theme |
| `$XDG_STATE_HOME/dms-flatpak-icons` | Last applied `mode:theme` |
| `$XDG_STATE_HOME/dms-papirus-icons` | Generated Papirus theme names and palette fingerprints |
| `$XDG_STATE_HOME/dms-libreoffice-icons` | Last applied `mode:style:theme-v5:<palette fingerprint>` |
| `$XDG_STATE_HOME/dms-libreoffice-icons.pending` | Icon/theme change waiting for LibreOffice exit |
| `$XDG_STATE_HOME/bluetooth/power` | Last adapter power value |

The Flatpak and Bluetooth paths are identical to the legacy scripts. To roll back:

1. Stop and disable the new units.
2. Restore the old script paths in Niri binds.
3. Re-enable `dms-flatpak-icons.service` and `bluetooth-state.service`.

No config files are rewritten by installation or removal.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Workspace cycling does nothing | Compositor detection (`NIRI_SOCKET`, `HYPRLAND_INSTANCE_SIGNATURE`, `SWAYSOCK`/`I3SOCK`, `MIRACLESOCK`, `MANGO_INSTANCE_SIGNATURE` or the running process), the matching IPC tool (`niri`, `hyprctl`, `swaymsg`/`scrollmsg`/`i3-msg`/`miracle-msg`), and `jq` availability |
| Flatpak icons never change | DMS theme value not `"System Default"`; `flatpak list --app` output; daemon logs |
| Icons change on host but not in one app | That app was installed after the last sync; run `flatpak-icons apply` |
| Papirus folders keep their old colors | `dms-companion-papirus-icons.service` enabled; `~/.local/share/icons/Papirus-Dark-DMS/index.theme` and the matching light theme exist; `dms-companion papirus-icons apply` completes without errors |
| Papirus folder colors do not match DMS | DMS `iconThemeDark`/`iconThemeLight` point to the generated `-DMS` names; the palette files `DankMatugenDark.colors` and `DankMatugenLight.colors` exist; check `$XDG_STATE_HOME/dms-papirus-icons` |
| Papirus icons look unchanged after a palette switch | `dms-companion-papirus-icons.service` enabled; `dms-companion papirus-icons apply` completes; check `$XDG_STATE_HOME/dms-papirus-icons` fingerprint vs palette files |
| Papirus source themes are not found | Install `papirus-icon-theme`, or point `DMS_PAPIRUS_SOURCE_ROOT` at the directory containing `Papirus-Dark` and `Papirus-Light` |
| LibreOffice icons or theme never change | `soffice` is installed; the icon theme for the selected family is installed; `dms-companion-libreoffice-icons.service` is enabled; check `registrymodifications.xcu` for `SymbolStyle`, `ApplicationAppearance`, and `CurrentColorScheme` |
| LibreOffice stays light in dark mode | Check `ApplicationAppearance=2` and `COLOR_SCHEME_LIBREOFFICE_DARK`; close and reopen LibreOffice after the switch |
| LibreOffice colors do not follow the scheme | Check `~/.local/share/color-schemes/DankMatugen.colors` and the palette fingerprint in `$XDG_STATE_HOME/dms-libreoffice-icons`; close and reopen LibreOffice |
| Ruler or area behind the page turns bright in dark mode | Check `BaseColor`/`AppBackground` `Light`/`Dark` values of `1776411`/`3289135` under `COLOR_SCHEME_LIBREOFFICE_DARK`; close and reopen LibreOffice after the switch |
| LibreOffice uses the wrong family | Check `family=` in `~/.config/dms-companion/libreoffice-icons.conf`; run `libreoffice-icons list` to see installed styles |
| LibreOffice icons or theme change after closing the app | Expected: profile edits are deferred while `soffice.bin` is running |
| Kitty stays dark after DMS switches to light | `dms-companion-kitty.service` enabled; native auto themes removed from Chezmoi; Kitty restarted once after removal; `kitten @ get-colors` inside Kitty shows the DMS background |
| Kvantum buttons lose contrast or stay on one theme | `dms-companion-kvantum.service` enabled; both `DmsGnomish` and `DmsGnomishLight` installed; check `~/.config/Kvantum/kvantum.kvconfig`; reopen running Qt apps |
| Bluetooth state is wrong at the greeter | Early system unit enabled; newest `/home/*/.local/state/bluetooth/power` contains `true` or `false`; check `journalctl -u dms-companion-bluetooth-early.service` |
| Bluetooth state resets after login | Bluetooth user daemon enabled; `$XDG_STATE_HOME/bluetooth/power` contains `true` or `false` |
| `pkexec` prompt cancelled | Toggle exits with status 1; no state is written |
| No `hciN` adapter appears | Run `dms-companion bluetooth root-fix` once, then retry the toggle |
| Panel autohide is not applied | `dms-companion panel status`; `jq` availability; `settings.json` bar selector; generated unit fallback logs |
| Splash never appears | `systemctl --user status dms-splash.service`; packaged unit `ConditionHost` versus hostname (GUI-bootstrap units have no host guard); Quickshell installed and graphical session active |
| GUI reports no CLI | `DMS_COMPANION_BIN`, GUI directory, or `/usr/bin/dms-companion` must point to an executable |

## Build and test

```sh
$ make
$ make test
$ make gui
$ make test-gui
```

The test suite contains C unit tests for decision logic and shell smoke tests
with stubbed `niri`, `dms`, `soffice`, and `gdbus`. The GUI smoke test loads the
QML tree offscreen and exits. No live DMS, Flatpak, LibreOffice, or Bluetooth
state is modified by the tests.

## Supported architectures

Packages target `x86_64` and `aarch64`. The RPM spec declares
`ExclusiveArch: x86_64 aarch64`, and the PKGBUILD lists both architectures.
Build aarch64 packages in an aarch64 Copr chroot or on an aarch64 host; the C
source is portable, but this x86_64 workspace does not cross-compile them.

## Design rationale

The binary uses `execvp` to call well-known desktop tools instead of
reimplementing D-Bus, JSON, or Flatpak clients. Pure decisions live in
`src/core.c`; process handling lives in `src/main.c`. This split keeps the
logic testable without a running session. The Qt/QML GUI is a separate binary:
it calls this CLI through `QProcess` and contains no runtime state logic of its
own.

## Credits

| Logo | Project | Used for |
| --- | --- | --- |
| <img src="https://raw.githubusercontent.com/niri-wm/niri/main/docs/wiki/logo/niri-logo.svg" alt="Niri logo" width="96"> | [Niri](https://github.com/niri-wm/niri) | Workspace IPC and keybindings |
| <img src="https://raw.githubusercontent.com/duxlabs-dev/dux-shell/master/assets/duxlogo.svg" alt="Dux Shell logo" width="96"> | [Dux Shell](https://github.com/duxlabs-dev/dux-shell) | DMS desktop integration |

Credit logos load from upstream URLs. The GUI package installs a gray,
borderless launcher icon adapted from the Dux Shell mark, with notice in
`ICON-NOTICE.md`; Dux Labs is not affiliated with this project.
