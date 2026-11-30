%global debug_package %{nil}
%bcond_with gui
%{!?dms_provider:%global dms_provider dms}
%{!?quickshell_provider:%global quickshell_provider quickshell}
# Default to an inert host guard; packagers set the hostname pattern explicitly.
%{!?dms_splash_host:%global dms_splash_host !*}

Name:           dms-companion
Version:        0.1.0
Release:        43%{?dist}
Summary:        C CLI and user daemons for DMS, Niri, Flatpak, LibreOffice, Kitty and Kvantum

License:        MIT
URL:            https://github.com/Anifyuli/dms-companion
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  gcc
BuildRequires:  make
BuildRequires:  jq
BuildRequires:  systemd-rpm-macros
%if %{with gui}
BuildRequires:  gcc-c++
BuildRequires:  qt5-qtbase-devel
BuildRequires:  qt5-qtdeclarative-devel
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
Requires:       qt5-qtbase
Requires:       qt5-qtdeclarative
Requires:       qt5-qtquickcontrols2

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
switches, LibreOffice icon and appearance sync with a selectable family, Kitty
color reloads when DMS rewrites its theme files, Kvantum theme switching that
follows the DMS light/dark mode, and Bluetooth power state persistence. Ships as
one CLI plus five systemd user daemons and one system unit that restores
Bluetooth power before the greeter starts.

%prep
%autosetup -n %{name}-%{version}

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
%systemd_user_post dms-companion-icons.service dms-companion-libreoffice-icons.service dms-companion-bluetooth.service dms-companion-kitty.service dms-companion-kvantum.service
%systemd_post dms-companion-bluetooth-early.service
if [ $1 -ge 2 ] && [ -x %{_bindir}/systemctl ]; then
    %{_bindir}/systemctl preset dms-companion-bluetooth-early.service >/dev/null 2>&1 || :
fi

%preun
%systemd_user_preun dms-companion-icons.service dms-companion-libreoffice-icons.service dms-companion-bluetooth.service dms-companion-kitty.service dms-companion-kvantum.service
%systemd_preun dms-companion-bluetooth-early.service

%postun
%systemd_user_postun_with_restart dms-companion-icons.service dms-companion-libreoffice-icons.service dms-companion-bluetooth.service dms-companion-kitty.service dms-companion-kvantum.service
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
%{_bindir}/dms-companion
%{_userunitdir}/dms-companion-icons.service
%{_userunitdir}/dms-companion-libreoffice-icons.service
%{_userunitdir}/dms-companion-bluetooth.service
%{_userunitdir}/dms-companion-kitty.service
%{_userunitdir}/dms-companion-kvantum.service
%{_unitdir}/dms-companion-bluetooth-early.service
%{_presetdir}/50-dms-companion.preset
%{_mandir}/man1/dms-companion.1*
%{_datadir}/bash-completion/completions/%{name}
%{_datadir}/zsh/site-functions/_%{name}
%{_datadir}/fish/vendor_completions.d/%{name}.fish
%{_datadir}/doc/%{name}/

%if %{with gui}
%files -n dms-companion-gui
%license %{_datadir}/licenses/dms-companion-gui/ICON-NOTICE.md
%license %{_datadir}/licenses/dms-companion-gui/MATERIAL-LICENSE.txt
%license %{_datadir}/licenses/dms-companion-gui/PAPIRUS-LICENSE.txt
%license %{_datadir}/licenses/dms-companion-gui/DASHBOARD-LICENSE.txt
%license %{_datadir}/licenses/dms-companion-gui/SIMPLEICONS-KITTY-LICENSE.txt
%{_bindir}/dms-companion-gui
%{_datadir}/applications/dms-companion-gui.desktop
%{_datadir}/icons/hicolor/256x256/apps/dms-companion-gui.png
%{_datadir}/icons/hicolor/512x512/apps/dms-companion-gui.png
%{_datadir}/icons/hicolor/scalable/apps/dms-companion-gui.svg

%files -n dms-companion-gui-splash
%{_datadir}/dms-companion/splash/shell.qml
%{_userunitdir}/dms-splash.service
%endif

%changelog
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
