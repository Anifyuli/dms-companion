%global debug_package %{nil}

Name:           dms-companion
Version:        0.1.0
Release:        1%{?dist}
Summary:        C CLI and user daemons for DMS, Niri and Flatpak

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

%{?systemd_ordering}

%description
A small C program that adds the missing glue around DMS on Niri:
wrap-around workspace cycling, Flatpak icon theme sync on light/dark
switches, and Bluetooth power state persistence. Ships as one CLI plus
two systemd user daemons.

%prep
%autosetup -n %{name}-%{version}

%build
%make_build

%install
%make_install PREFIX=%{_prefix}
install -Dm644 LICENSE %{buildroot}%{_datadir}/licenses/%{name}/LICENSE
install -Dm644 README.md %{buildroot}%{_datadir}/doc/%{name}/README.md

%check
%{__make} test

%post
%systemd_user_post dms-companion-icons.service dms-companion-bluetooth.service

%preun
%systemd_user_preun dms-companion-icons.service dms-companion-bluetooth.service

%postun
%systemd_user_postun_with_restart dms-companion-icons.service dms-companion-bluetooth.service

%files
%license %{_datadir}/licenses/%{name}/LICENSE
%doc %{_datadir}/doc/%{name}/README.md
%{_bindir}/dms-companion
%{_userunitdir}/dms-companion-icons.service
%{_userunitdir}/dms-companion-bluetooth.service

%changelog
* Sat Nov 28 2026 Anifyuliansyah <anifyuli007@outlook.co.id> - 0.1.0-1
- Initial C packaging
