%global debug_package %{nil}

Name:           dms-companion
Version:        0.1.0
Release:        23%{?dist}
Summary:        C CLI and user daemons for DMS, Niri, Flatpak, LibreOffice, Kitty and Kvantum

License:        MIT
URL:            https://github.com/Anifyuli/dms-companion
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  gcc
BuildRequires:  make
BuildRequires:  jq
BuildRequires:  systemd-rpm-macros

Requires:       coreutils
Requires:       glib2
Requires:       jq
Requires:       polkit

ExclusiveArch:  x86_64 aarch64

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

%install
%make_install PREFIX=%{_prefix}

%check
%{__make} test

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

%changelog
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
