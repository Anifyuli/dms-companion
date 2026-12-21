%global debug_package %{nil}
%bcond_without gui
%{!?dms_provider:%global dms_provider dms}
%{!?quickshell_provider:%global quickshell_provider quickshell}
# Default to an inert host guard; packagers set the hostname pattern explicitly.
%{!?dms_splash_host:%global dms_splash_host !*}

Name:           dms-companion
Version: 0.8.4
Release:        1%{?dist}
Summary:        C CLI and user daemons for DMS, Niri, Flatpak, LibreOffice, Kitty, Kvantum and Papirus

License:        MIT
URL:            https://github.com/Anifyuli/dms-companion
# Source0 is only declared for tarball builds (Copr passes -Ddms_tarball_source).
# OBS scmsync feeds loose sources, where a declared-but-missing tarball fails
# rpm's source verification; %prep falls back to copying SOURCES files.
%if %{defined dms_tarball_source}
Source0:        %{name}-%{version}.tar.gz
%endif

BuildRequires:  gcc
BuildRequires:  make
BuildRequires:  jq
BuildRequires:  systemd-rpm-macros
%if %{with gui}
BuildRequires:  gcc-c++
# openSUSE uses qt6-base-devel/qt6-declarative-devel; Fedora/RHEL use qt6-qtbase-devel.
%if 0%{?suse_version}
BuildRequires:  qt6-base-devel
BuildRequires:  qt6-base-common-devel
BuildRequires:  qt6-declarative-devel
%else
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qt6-qtdeclarative-devel
%endif
%endif

Requires:       coreutils
Requires:       glib2
Requires:       jq
Requires:       polkit

ExclusiveArch:  x86_64 aarch64

%if %{with gui}
%package -n dms-companion-gui
Summary:        Qt/QML Material control plane for dms-companion
Requires:       dms-companion = %{version}-%{release}
Requires:       %{dms_provider}
Requires:       %{quickshell_provider}
%if 0%{?suse_version}
Requires:       libQt6Gui6
Requires:       libQt6Quick6
%else
Requires:       qt6-qtbase
Requires:       qt6-qtdeclarative
%endif

%description -n dms-companion-gui
A separate Qt/QML Material control plane for previewing splash settings,
editing DMS and Niri keybinds, and driving headless dms-companion
commands. It never writes Kvantum or companion state files directly.

%package -n dms-companion-gui-splash
Summary:        Host-guarded Quickshell splash
Requires:       dms-companion-gui = %{version}-%{release}
Requires:       %{dms_provider}
Requires:       %{quickshell_provider}

%description -n dms-companion-gui-splash
Quickshell splash and user unit. The unit uses a hostname condition so it only
starts on matching machines and never renders elsewhere.
%endif

%{?systemd_ordering}

%description
A small C program that adds the missing glue around DMS on Niri:
wrap-around workspace cycling, Flatpak icon theme sync on light/dark
switches, Papirus folder icon recoloring from the DMS palette, LibreOffice icon
and appearance sync with a selectable family, Kitty color reloads when DMS
rewrites its theme files, Kvantum theme switching that follows the DMS
light/dark mode, and Bluetooth power state persistence. Ships as one CLI plus
six systemd user daemons and one system unit that restores Bluetooth power
before the greeter starts.

%prep
# Supports both tarball builds (Copr/local rpmbuild) and OBS scmsync checkouts
# (where source files are extracted into SOURCES without Source0 tarball).
%setup -q -T -c -n %{name}-%{version}
if [ -f "%{SOURCE0}" ]; then
  tar -xzf "%{SOURCE0}" --strip-components=1
else
  shopt -s dotglob nullglob
  for f in "%{_sourcedir}"/*; do
    base="$(basename "$f")"
    case "$base" in
      *.spec|*.obscpio|*.obsinfo|_scmsync.obsinfo) ;;
      *) cp -a "$f" . ;;
    esac
  done
fi

%build
%make_build
%if %{with gui}
%make_build gui
%endif

%install
%make_install PREFIX=%{_prefix}
%if %{with gui}
%{__make} install-gui DESTDIR=%{buildroot} PREFIX=%{_prefix}
%{__make} install-splash DESTDIR=%{buildroot} PREFIX=%{_prefix} DMS_SPLASH_HOST='%{dms_splash_host}'
%endif

%check
%{__make} test
%if %{with gui}
%{__make} test-gui
%endif

%post
%systemd_user_post dms-companion-icons.service dms-companion-libreoffice-icons.service dms-companion-bluetooth.service dms-companion-kitty.service dms-companion-kvantum.service dms-companion-papirus-icons.service dms-companion-greeter.service
%systemd_post dms-companion-bluetooth-early.service
if [ $1 -ge 2 ] && [ -x %{_bindir}/systemctl ]; then
    %{_bindir}/systemctl preset dms-companion-bluetooth-early.service >/dev/null 2>&1 || :
fi

%preun
%systemd_user_preun dms-companion-icons.service dms-companion-libreoffice-icons.service dms-companion-bluetooth.service dms-companion-kitty.service dms-companion-kvantum.service dms-companion-papirus-icons.service dms-companion-greeter.service
%systemd_preun dms-companion-bluetooth-early.service

%postun
%systemd_user_postun_with_restart dms-companion-icons.service dms-companion-libreoffice-icons.service dms-companion-bluetooth.service dms-companion-kitty.service dms-companion-kvantum.service dms-companion-papirus-icons.service dms-companion-greeter.service
%systemd_postun dms-companion-bluetooth-early.service

%if %{with gui}
%post -n dms-companion-gui-splash
%systemd_user_post dms-splash.service

%preun -n dms-companion-gui-splash
%systemd_user_preun dms-splash.service

%postun -n dms-companion-gui-splash
%systemd_user_postun dms-splash.service
%endif

%files
%license %{_datadir}/licenses/%{name}/LICENSE
%dir %{_datadir}/licenses/%{name}
%{_bindir}/dms-companion
%{_userunitdir}/dms-companion-icons.service
%{_userunitdir}/dms-companion-libreoffice-icons.service
%{_userunitdir}/dms-companion-bluetooth.service
%{_userunitdir}/dms-companion-kitty.service
%{_userunitdir}/dms-companion-kvantum.service
%{_userunitdir}/dms-companion-papirus-icons.service
%{_userunitdir}/dms-companion-greeter.service
%{_unitdir}/dms-companion-bluetooth-early.service
%{_presetdir}/50-dms-companion.preset
%{_mandir}/man1/dms-companion.1*
%{_datadir}/bash-completion/completions/%{name}
%{_datadir}/zsh/site-functions/_%{name}
%{_datadir}/fish/vendor_completions.d/%{name}.fish
%dir %{_datadir}/fish
%dir %{_datadir}/fish/vendor_completions.d
%{_datadir}/doc/%{name}/
%dir %{_datadir}/dms-companion
%{_datadir}/dms-companion/shell/

%if %{with gui}
%files -n dms-companion-gui
%license %{_datadir}/licenses/dms-companion-gui/ICON-NOTICE.md
%license %{_datadir}/licenses/dms-companion-gui/MATERIAL-LICENSE.txt
%license %{_datadir}/licenses/dms-companion-gui/PAPIRUS-LICENSE.txt
%license %{_datadir}/licenses/dms-companion-gui/DASHBOARD-LICENSE.txt
%license %{_datadir}/licenses/dms-companion-gui/SIMPLEICONS-KITTY-LICENSE.txt
%dir %{_datadir}/licenses/dms-companion-gui
%{_bindir}/dms-companion-gui
%{_datadir}/applications/dms-companion-gui.desktop
%dir %{_datadir}/icons/hicolor
%dir %{_datadir}/icons/hicolor/256x256
%dir %{_datadir}/icons/hicolor/256x256/apps
%dir %{_datadir}/icons/hicolor/512x512
%dir %{_datadir}/icons/hicolor/512x512/apps
%dir %{_datadir}/icons/hicolor/scalable
%dir %{_datadir}/icons/hicolor/scalable/apps
%{_datadir}/icons/hicolor/256x256/apps/dms-companion-gui.png
%{_datadir}/icons/hicolor/512x512/apps/dms-companion-gui.png
%{_datadir}/icons/hicolor/scalable/apps/dms-companion-gui.svg

%files -n dms-companion-gui-splash
%dir %{_datadir}/dms-companion/splash
%{_datadir}/dms-companion/splash/shell.qml
%{_userunitdir}/dms-splash.service
%endif

%changelog
* Mon Dec 21 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.8.4-1
- Fix Debian native package version for OBS (no revision suffix)
- Add root dms-companion.spec for OBS scmsync RPM builds
- Improve Qt6 moc/rcc discovery for Debian/Ubuntu builds

* Mon Dec 21 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.8.3-1
- Gate revealIgnoreApps panel suppression behind the Hide Panel (autohide) option
- Add Debian packaging for OBS builds

* Mon Dec 21 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.8.2-1
- Resolve DMS 2.2 embedded shell under XDG_RUNTIME_DIR/dms-shell and re-point stale overlay symlinks
- Rebase keyutils shell patch for split glyph maps
- bluetooth key: adaptive hardware-key handler following EC rfkill toggles
- Unprivileged rfkill unblock with pkexec fallback

* Sun Dec 20 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.8.1-1
- GUI: colorize sidebar/page icons per DMS Settings tones (fix missing sidebar tone pass-through)
- GUI: colorize Overview/Actions/Panel/Splash/Shortcuts/Binds/LibreOffice/Status rows
- GUI: reduce Actions Refresh-to-subtitle gap; wrap splash detail values (no stacked drop)
- GUI: make disabled button icon/label visible (disabledText alpha)
- GUI: command/daemon log box contrast; prev/next workspace icons consistent; cooldown uses schedule icon
- Splash: wait for splash exit before starting dms.service (Type=oneshot) to avoid panel flash

* Sun Dec 20 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.8.0-1
- Add bluetooth key: adaptive hardware-key handler that follows EC rfkill
  toggles (ThinkPad Fn+F10) and keeps the adapter visible like Windows
- Unblock Bluetooth rfkill without pkexec; escalate only as fallback
- Self-heal Bluetooth daemon: retry unblock while the adapter is absent
- Colorful per-page sidebar icons in the GUI
- GUI polish: combo/field/key-capture controls, DUX logo, window buttons

* Sat Dec 19 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.7.9-1
- Guard shell overlay apply against DMS 2.2+ embedded shells: refuse to write
  DMS_SHELL_DIR drop-in when overlay/upstream has no shell.qml (prevents crash-loop)
- shell status reports upstream shell.qml presence

* Sat Dec 05 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.7.4-1
- Package bundled DMS shell patches under share/dms-companion/shell
- Rename shell overlay dir to dms-shell/companion and look up patches
  in both the user data dir and the system share dir

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-59
- Drop the application info dialog and its header info button
- Refresh documentation, man page date, and package metadata for the current release
- Build RPMs from Git via the Copr SCM webhook; no manual SRPM upload

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-58
- Cache the GUI theme for instant startup colors and fix the credits dialog

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-57
- Restore the status page, toasts, preview shortcut, and CI checks

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-56
- Bootstrap splash configuration and its user unit on first run

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-55
- Add configurable splash indicator color and spinner styles

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-54
- Show a toast notification when a GUI command completes

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-53
- Show a daemon start/stop button on the Bluetooth row

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-52
- Enable GUI subpackages by default and drop the duplicate Qt declarative requirement

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-51
- Drop the status page and add an info icon for credits

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-50
- Remove status page debug readout

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-49
- Use language codes instead of flag glyphs and fix status row layout

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-48
- Migrate the control plane to Qt 6

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-47
- Use explicit status rows, real flag SVGs, and the revised credits layout

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-46
- Track all QML and flag assets for qrc rebuilds

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-45
- Correct the DMS expansion to Dux Modular Shell

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-44
- Add flag icons to the language picker and a credits description

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-43
- Separate distro and Dux logo sizes

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-42
- Add flag labels to the language dropdown

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-41
- Show related units on the status page and credits author and stack

* Tue Dec 01 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-40
- Add i18n, status and credits pages, and a Bluetooth service pill

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-39
- Add the splash draft-save flow, Bluetooth power switch, and more splash parameters

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-38
- Reorganize the splash page, reset preferences, and detect logos

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-37
- Add flexible splash branding and DMS-style window controls

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-36
- Add splash layout variants

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-35
- Compact empty binds, live status, and editable splash preferences

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-34
- Derive LibreOffice palette colors from the active DMS color scheme
- Bump LibreOffice theme cache key to include the palette fingerprint
- Keep splash data read-only on the Splash page
- Add keyboard recorders for DMS shortcuts and Niri binds; empty binds show a compact centered Add button
- Add a cooldown stepper on the Niri binds page
- Fix dropdown popups, popup height, and selected-text contrast with a local combo control
- Open DMS Settings from the search-bar logo and restore frameless windows correctly
- Match DMS Settings header controls: 32px circular buttons, unscaled 20px glyphs, muted close
- Give the overview DMS version its own tag icon
- Route overview rows to Wallpaper & colors, DMS About, and linked companion pages
- Show LibreOffice theme status and icon family in the overview
- Show live Bluetooth adapter power in the overview
- Sync the Actions Bluetooth pill to real adapter power instead of daemon state
- Avoid pkexec unless rfkill soft-blocks Bluetooth, verify power, and persist only the verified value
- Expose LibreOffice system-theme sync on its page
- Fix LibreOffice daemon status pill key and Title Case Overview values
- Move page names into page content; shrink header title and fix close contrast
- Collapse the sidebar at narrow restored widths
- Match Dux window-control metrics and use the borderless Dux launcher mark
- Install the launcher as a FreeDesktop hicolor scalable SVG plus PNG renders
- Bind GUI shortcuts through DMS keybinds instead of a private shortcuts file
- Use DMS-style frameless window controls with maximize/restore and close only
- Refresh app icons, launcher badge, status pills, locale default, and licenses
- Name the desktop launcher Companion only

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-33
- Use monochrome Paper and Material icons for app and system rows
- Align the GUI header with DMS breadcrumb typography
- Ship Paper and Material icon license notices

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-32
- Port buttons to Dux metrics: centered content, 40x58 sizing, pill and press morph
- Use keyboard-only focus rings, hover and pressed state layers, and muted tonal containers

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-31
- Align buttons with Material 3 filled, tonal, and outlined roles
- Use tonal pills for secondary actions and theme-derived container colors

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-30
- Add fullscreen-only panel autohide mode in CLI, GUI, docs, and completions
- Follow live DMS light and dark surfaces in the GUI theme
- Use uniform spacing between sidebar menu items

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-29
- Make selected sidebar and combo pills opaque muted surfaces
- Keep all secondary button pills on the same muted surface

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-28
- Restore muted pill surfaces for secondary panel actions
- Even out sidebar group spacing and keep dividers consistent

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-27
- Use Material button variants for header, panel, input, and LibreOffice actions
- Keep panel switch synced to CLI state after every command

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-26
- Match Dux Settings metrics, dark surfaces, grouped rows, and icon system
- Replace launcher mark with MIT-licensed Dux Shell artwork

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-25
- Add headless panel autohide config and DMS bar IPC actions
- Add optional Qt/QML Material GUI control plane
- Add host-configurable Quickshell splash subpackage
- Add original GUI icon with person badge

* Mon Nov 30 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-23
- Switch Kvantum theme with DMS light/dark mode
- Watch generated DMS colors for Kvantum theme changes
- Add kvantum apply and kvantum daemon commands

* Sun Nov 29 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-22
- Ignore synthetic BlueZ power during reinit and reapply saved power

* Sun Nov 29 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-21
- Reload Kitty config when DMS rewrites its theme colors
- Warn when native Kitty auto themes override DMS colors

* Sun Nov 29 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-20
- Make --help describe every command and action

* Sun Nov 29 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-19
- Add Bash, Zsh, and Fish completion for commands and subcommands
- Link README to English and Indonesian guides with language flags
- Handle test cleanup status to keep RPM builds warning-free

* Sun Nov 29 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-18
- Disable BlueZ AutoEnable and reapply saved power after suspend or resume
- Do not record resume-time adapter power as user preference
- Accept arbitrary LibreOffice icon families without fixed-list fallback
- Add libreoffice-icons list for installed icon style discovery
- Escape icon style values before writing LibreOffice XML

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-17
- Keep only the LibreOffice paper bright in dark mode
- Restore dark ruler and dark application background behind the page

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-16
- Keep the LibreOffice ruler white in dark mode
- Darken the application background behind the page

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-15
- Revalidate the LibreOffice profile every five seconds
- Reapply Light/Dark colors dropped when LibreOffice rewrites the profile

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-14
- Keep LibreOffice document paper white while application chrome follows DMS mode
- Write Light/Dark scheme colors and enable theming for LibreOffice 25.2+
- Bump LibreOffice theme cache key to theme-v4

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-13
- Sync LibreOffice appearance and explicit scheme colors with DMS mode
- Fix XCU patch detection when the desired value is already present

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-12
- Replace every existing LibreOffice SymbolStyle entry, not just the first Misc item

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-11
- Generalize the LibreOffice icon daemon description

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-10
- Add configurable LibreOffice icon family with Papirus default
- Support Colibre, Breeze, and Sifr light/dark variants

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-9
- Keep inserted SymbolStyle inside the Misc registry item

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-8
- Sync LibreOffice Papirus icon variants with DMS light/dark mode
- Defer changes until LibreOffice exits to avoid profile overwrite

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-7
- Document Copr installation and remote project credits
- Publish x86_64 and aarch64 builds for Fedora 43-45 and EPEL 10
- Keep the MIT license, matching Dux Shell

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-6
- Retry BlueZ power writes and log failures during early boot

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-5
- Skip cleanly when no saved Bluetooth state exists

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-4
- Apply newest saved Bluetooth power before the greeter starts
- Enable the early unit on upgrades from previous releases

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-3
- Flush daemon stdout to the journal
- Declare x86_64 and aarch64 build architectures

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-2
- Add man page and English/Indonesian documentation

* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-1
- Initial C packaging
