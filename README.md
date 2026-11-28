# dms-companion

Satu program C + dua daemon systemd user untuk menambal bagian yang belum ada
di setup DMS + Niri: workspace wrap-around, sinkron ikon Flatpak saat DMS
berganti light/dark, dan persistensi power state Bluetooth.

Perintah:

```
dms-companion workspace next|prev
dms-companion flatpak-icons apply|daemon
dms-companion bluetooth toggle|daemon|root-fix
```

## Skrip lama -> perintah baru

| Skrip lama di `~/.local/bin` | Pengganti |
| --- | --- |
| `niri-cycle-workspace.sh` | `dms-companion workspace next\|prev` |
| `papirus-flatpak.sh` | `dms-companion flatpak-icons apply` |
| `dms-flatpak-icons.sh` | `dms-companion flatpak-icons daemon` |
| `bluetooth-state.sh` | `dms-companion bluetooth daemon` |
| `bluetooth-toggle.sh` | `dms-companion bluetooth toggle` |
| `bluetooth-root-fix.sh` | `dms-companion bluetooth root-fix` |

State lama tetap dipakai, jadi tidak ada reset:
`~/.local/state/dms-flatpak-icons` dan `~/.local/state/bluetooth/power`.

## Build & test

```
make
make test
make DESTDIR=/tmp/dms-companion-root install
```

## Install RPM (Fedora)

```
make dist
cp dms-companion-0.1.0.tar.gz ~/rpmbuild/SOURCES/
cp packaging/dms-companion.spec ~/rpmbuild/SPECS/
rpmbuild -ba ~/rpmbuild/SPECS/dms-companion.spec
sudo dnf install ~/rpmbuild/RPMS/$(uname -m)/dms-companion-0.1.0-1.fc*.$(uname -m).rpm
```

Untuk Copr, tar + `.spec` di atas cukup diunggah ke project Copr. Belum ada
publish otomatis dari repo ini.

## Install Arch

```
make dist
# letakkan dms-companion-0.1.0.tar.gz di folder PKGBUILD, lalu:
sha256sum dms-companion-0.1.0.tar.gz  # isi sha256sums di PKGBUILD
makepkg -si
```

## Migrasi dari skrip lama (setelah install)

```
systemctl --user daemon-reload
systemctl --user disable --now dms-flatpak-icons.service bluetooth-state.service
systemctl --user enable --now dms-companion-icons.service dms-companion-bluetooth.service
```

Lalu ganti path absolute di `~/.config/niri/dms/binds.kdl` dari
`/home/<user>/.local/bin/niri-cycle-workspace.sh` menjadi `dms-companion workspace next`
atau `dms-companion workspace prev`.

Root fix Bluetooth hanya perlu sekali: `dms-companion bluetooth root-fix`.

Tidak dikirim: perubahan config Niri/DMS, penghapusan skrip lama, publish Copr.
