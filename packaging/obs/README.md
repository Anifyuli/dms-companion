# OBS packaging notes

This directory contains an OBS source service template for `dms-companion`.

## Model

- Source is fetched from GitHub tag/branch via `obs_scm`.
- `_service` extracts `packaging/dms-companion.spec` for RPM builds.
- `_service` also extracts `debian/*` so the same OBS package can build Debian/Ubuntu packages when the OBS project/repo is configured for Deb builds.
- OBS project should provide distro dependencies (Qt6, systemd macros, debhelper, etc.).

## Suggested OBS setup

1. Create OBS package `dms-companion`.
2. Add `packaging/obs/_service` as `_service` in OBS package.
3. Enable source services on server side.
4. Configure repositories:
   - openSUSE Tumbleweed / Leap (RPM)
   - Debian / Ubuntu targets (Deb) as needed
5. For Debian/Ubuntu builds in OBS, use source service mode and ensure project has `debbuild`/Deb build enabled per OBS project config.

## Local validation

- RPM: `rpmbuild -ba packaging/dms-companion.spec` (with matching Source0 tarball)
- Deb: `dpkg-buildpackage -us -uc -b` from extracted source containing `debian/`

## Notes

- `debian/source/format` is `3.0 (native)` in-repo. For OBS tarball-from-git builds this is workable when building from extracted source; if you switch to quilt workflow, adjust source format and orig tarball naming.
- GUI build needs Qt6 moc/rcc discoverable; Makefile now auto-detects common paths.
