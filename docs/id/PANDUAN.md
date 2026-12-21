# Panduan penggunaan (Bahasa Indonesia)

`dms-companion` adalah satu program C yang dipakai bersama DMS pada sesi
kompositor yang didukung. Workspace cycling mendeteksi otomatis Niri (teruji),
Hyprland, Sway, Scroll, Miracle WM, dan MangoWC (sudah diimplementasikan tapi
belum teruji). Program ini menangani delapan hal kecil yang belum dicakup DMS
atau kompositor:
workspace wrap-around, sinkronisasi ikon Flatpak, pewarnaan ulang ikon folder
Papirus dari palet DMS, sinkronisasi ikon dan tema LibreOffice yang bisa dipilih
familinya, reload warna Kitty, pengalihan tema Kvantum, persisten daya
Bluetooth, dan konfigurasi autohide panel headless.
GUI Qt/QML Material opsional hanya berperangkat kontrol terhadap CLI.

Untuk ringkasan proyek, perintah packaging, dan catatan keamanan, lihat
[README](../../README.md). Dokumen ini fokus pada pemakaian sehari-hari.

Perintah memakai `$` untuk shell user biasa; aksi root lewat `sudo`.

## Instalasi

<p>
  <img src="https://cdn.simpleicons.org/fedora/51A2DA" alt="Fedora" height="24" />
  <img src="https://docs.fedoraproject.org/en-US/epel/_images/epel-logo.svg" alt="EPEL" height="24" />
  <img src="https://cdn.simpleicons.org/opensuse/73BA25" alt="openSUSE" height="24" />
  <img src="https://cdn.simpleicons.org/debian/A81D33" alt="Debian" height="24" />
  <img src="https://cdn.simpleicons.org/ubuntu/E95420" alt="Ubuntu" height="24" />
</p>

**Fedora / EPEL 10 (Copr)** — Fedora 43/44/45 dan EPEL 10, `x86_64`/`aarch64`:

```sh
$ sudo dnf install 'dnf-command(copr)'
$ sudo dnf copr enable anifyuliansyah/dms-companion
$ sudo dnf install dms-companion
```

Di EPEL 10, pasang `epel-release` terlebih dahulu.

**openSUSE (OBS)** — Tumbleweed, Slowroll, Leap 16.1:

```sh
$ sudo zypper ar -f \
    https://download.opensuse.org/repositories/home:/shukaku/openSUSE_Tumbleweed/home:shukaku.repo
$ sudo zypper --gpg-auto-import-keys refresh
$ sudo zypper install dms-companion
```

Ganti `openSUSE_Tumbleweed` dengan `openSUSE_Slowroll` atau `16.1` sesuai
kebutuhan.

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

Ganti `Debian_13` dengan nama repo yang sesuai.

Setelah instalasi, tambahkan bind workspace untuk kompositor Anda (contoh Niri
di bawah), aktifkan daemon user, lalu
restart sekali agar unit Bluetooth sebelum greeter menerapkan state daya
terakhir.

## Peta perintah

| Kebutuhan | Perintah |
| --- | --- |
| Tampilkan bantuan perintah yang deskriptif | `dms-companion --help` |
| Fokus workspace berikutnya dengan wrap-around | `dms-companion workspace next` |
| Fokus workspace sebelumnya dengan wrap-around | `dms-companion workspace prev` |
| Paksa sinkron ikon sekarang | `dms-companion flatpak-icons apply` |
| Jalankan pengawas ikon Flatpak di foreground | `dms-companion flatpak-icons daemon` |
| Bangun ulang tema folder Papirus dari palet DMS sekarang | `dms-companion papirus-icons apply` |
| Jalankan pengawas palet Papirus | `dms-companion papirus-icons daemon` |
| Tampilkan gaya ikon LibreOffice yang terpasang | `dms-companion libreoffice-icons list` |
| Terapkan ikon dan tema LibreOffice sesuai config sekarang | `dms-companion libreoffice-icons apply` |
| Jalankan pengawas ikon dan tema LibreOffice | `dms-companion libreoffice-icons daemon` |
| Segarkan kitty.conf agar warna DMS dimuat sekarang | `dms-companion kitty apply` |
| Jalankan pengawas konfigurasi Kitty | `dms-companion kitty daemon` |
| Pilih tema Kvantum sesuai mode DMS sekarang | `dms-companion kvantum apply` |
| Jalankan pengawas tema Kvantum | `dms-companion kvantum daemon` |
| Segarkan slot tema dms-greeter sekali | `dms-companion greeter sync` |
| Jalankan pengawas tema greeter | `dms-companion greeter daemon` |
| Terapkan state Bluetooth terbaru sebelum greeter | `dms-companion bluetooth apply-saved` |
| Toggle daya Bluetooth dan simpan hasilnya | `dms-companion bluetooth toggle` |
| Jalankan pengawas state Bluetooth | `dms-companion bluetooth daemon` |
| Terapkan perbaikan booting Bluetooth sekali | `dms-companion bluetooth root-fix` |
| Periksa config autohide panel dan status bar DMS | `dms-companion panel status` |
| Simpan dan terapkan ulang pengaturan panel | `dms-companion panel reload\|enable\|disable\|fullscreen\|delay\|target\|reveal-corners\|reveal-corner-size\|reveal-ignore\|suppress` |
| Periksa/bangun ulang overlay shell DMS yang dipatch | `dms-companion shell status\|apply\|restore` |

## Pelengkap shell

Paket yang terpasang menyertakan pelengkap untuk Bash, Zsh, dan Fish.
Pelengkap mencakup subperintah utama serta aksinya, termasuk
`papirus-icons apply`, `libreoffice-icons list`, `kitty daemon`,
`kvantum daemon`, `bluetooth root-fix`, dan `panel status`.

| Shell | Jalur terpasang |
| --- | --- |
| Bash | `/usr/share/bash-completion/completions/dms-companion` |
| Zsh | `/usr/share/zsh/site-functions/_dms-companion` |
| Fish | `/usr/share/fish/vendor_completions.d/dms-companion.fish` |

Bash dan Fish memuat jalur itu otomatis. Zsh perlu memasukkan
`/usr/share/zsh/site-functions` ke `fpath` sebelum `compinit`. File sumber ada
di repositori pada direktori `completions/`.

## Keybind Niri

Ganti path absolut skrip lama di `~/.config/niri/dms/binds.kdl`:

```kdl
Mod+Page_Down { spawn "dms-companion" "workspace" "next"; }
Mod+Page_Up    { spawn "dms-companion" "workspace" "prev"; }
Mod+U          { spawn "dms-companion" "workspace" "next"; }
Mod+I          { spawn "dms-companion" "workspace" "prev"; }

Mod+WheelScrollDown cooldown-ms=150 { spawn "dms-companion" "workspace" "next"; }
Mod+WheelScrollUp   cooldown-ms=150 { spawn "dms-companion" "workspace" "prev"; }
```

Reload Niri setelah mengubah config.

## Unit sistem dan daemon user

`dms-companion-bluetooth-early.service` adalah oneshot root yang dijalankan
setelah `bluetooth.service` dan sebelum `greetd.service` /
`display-manager.service`. Unit ini memanggil
`dms-companion bluetooth apply-saved`, sehingga nilai daya terbaru diterapkan
sebelum greeter muncul. RPM mengaktifkannya lewat preset; di Arch:

```sh
$ sudo systemctl enable dms-companion-bluetooth-early.service
```

Cek status dan log:

```sh
$ systemctl status dms-companion-bluetooth-early.service
$ journalctl -u dms-companion-bluetooth-early.service
```

Aktifkan unit user setelah instalasi:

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

Cek status dan log:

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
`dms-companion-kvantum.service`, dan `dms-companion-greeter.service` selalu
restart. `dms-companion-bluetooth.service` hanya restart saat gagal.
Ketujuhnya memakai `WantedBy=default.target`.

## Cara kerja sinkron ikon

1. `dms ipc call theme getMode` menentukan `light` atau `dark`.
2. `dms ipc call settings get iconThemeDark|iconThemeLight` mengambil nama theme.
3. Daftar aplikasi Flatpak diambil lewat `flatpak list --app --columns=application`.
4. Tiap aplikasi menjalankan
   `gsettings set org.gnome.desktop.interface icon-theme THEME`
   melalui `flatpak run --command=gsettings`.
5. Pasangan `mode:theme` disimpan di `$XDG_STATE_HOME/dms-flatpak-icons`.

Daemon memantau sinyal portal
`org.freedesktop.portal.Settings.SettingChanged` untuk
`org.gnome.desktop.interface color-scheme`. Sinyal berulang untuk mode yang
sudah diterapkan diabaikan. Nilai `"System Default"` dilewati.

Aplikasi Flatpak baru tidak mewarisi hasil cache. Jalankan
`dms-companion flatpak-icons apply` setelah menginstal aplikasi baru.

## Cara kerja pewarnaan ulang ikon Papirus

1. Generator membaca palet aktif dari
   `~/.local/share/color-schemes/DankMatugenDark.colors` dan
   `DankMatugenLight.colors`, dengan fallback ke `DankMatugen.colors`.
2. Setiap ikon SVG dirotasi hue-nya ke warna aksen DMS dengan saturasi dan
   lightness dipertahankan, sehingga ikon aplikasi, perangkat, mimetype, dan
   places semuanya mengikuti palet. Warna netral tidak diubah.
3. Ikon folder dan `user-*` mendapat perlakuan khusus: warna background dan
   alternate dari selection menjadi badan dan tepi folder (warna lebih terang
   menjadi badan), dan foreground selection menjadi warna glyph.
4. Tema ditulis sebagai `Papirus-Dark-DMS`, `Papirus-Light-DMS`, dan base
   bersama `Papirus-DMS` di `~/.local/share/icons`. Symlink direktori Papirus
   dipertahankan; tautan yang mengarah ke tema `Papirus` dasar ditulis ulang ke
   `Papirus-DMS` (tema light mewujudkan direktori `places`-nya agar warna
   folder light tetap benar).
5. Nama tema hasil dan sidik jari palet disimpan di
   `$XDG_STATE_HOME/dms-papirus-icons`.

`papirus-icons apply` selalu membangun ulang semua tema dan membersihkan cache
ikon KDE. `papirus-icons daemon` memeriksa kedua file palet setiap detik,
membangun ulang saat sidik jari berubah, mengulang target yang belum ada setiap
30 detik, dan memaksa sinkron ikon Flatpak setelah pembangunan berhasil.

Sufiks bawaan adalah `-DMS`. Bila `iconThemeDark`/`iconThemeLight` di DMS masih
menunjuk nama lawas `-Gruvbox`, daemon memperbarui pengaturan ke nama hasil
generator secara otomatis. Sesuaikan `DMS_PAPIRUS_SOURCE_ROOT`,
`DMS_PAPIRUS_ICON_ROOT` (atau `PAPIRUS_GRUVBOX_ICON_ROOT`), dan
`DMS_PAPIRUS_SUFFIX` bila memakai sumber atau direktori output lain.

## Cara kerja sinkron ikon dan tema LibreOffice

1. `dms ipc call theme getMode` menentukan `light` atau `dark`.
2. Config family opsional memilih gaya ikon LibreOffice apa pun, yang bisa dilihat
   dengan `libreoffice-icons list` atau ditulis manual.
3. Mode light memakai gaya itu apa adanya; mode dark mengutamakan varian
   `_dark` jika terpasang, jika tidak tetap memakai gaya yang dikonfigurasi.
4. Tampilan ditetapkan eksplisit: `ApplicationAppearance` bernilai `1` untuk
   light atau `2` untuk dark, dan `CurrentColorScheme` bernilai
   `COLOR_SCHEME_LIBREOFFICE_LIGHT` atau `COLOR_SCHEME_LIBREOFFICE_DARK`.
   Warna UI ditulis eksplisit ke skema terpilih karena skema bawaan
   membiarkannya otomatis dan dapat mewarisi tema GTK yang terang. Warna kertas
   dokumen tetap putih dan `UseOnlyWhiteDocBackground` selalu aktif. Saat mode
   gelap, semua selain kertas—termasuk penggaris dan area di belakang
   halaman—tetap gelap.
5. Warna UI diambil dari
   `~/.local/share/color-schemes/DankMatugen.colors`. Peran window, view,
   button, selection, header, dan inactive dipetakan ke palet LibreOffice;
   kunci yang tidak ada memakai default light/dark bawaan. Warna kertas,
   font, dan batas dokumen tetap konstan.
6. Companion memindai `/proc` mencari proses `soffice.bin`.
7. Saat LibreOffice tertutup, `SymbolStyle`, `ApplicationAppearance`,
   `CurrentColorScheme`, `UseOnlyWhiteDocBackground`, dan warna skema diganti
   secara atomik di
   `$XDG_CONFIG_HOME/libreoffice/4/user/registrymodifications.xcu`, atau
   `~/.config/libreoffice/4/user/registrymodifications.xcu` jika
   `XDG_CONFIG_HOME` tidak disetel.
8. Saat LibreOffice berjalan, companion menulis
   `$XDG_STATE_HOME/dms-libreoffice-icons.pending` dan mencoba lagi setelah
   aplikasi keluar, supaya profil tidak ditimpa saat shutdown.
9. State `mode:style:theme-v5:<sidik jari palet>` yang berhasil disimpan di
   `$XDG_STATE_HOME/dms-libreoffice-icons`, sehingga perubahan palet
   memberlakukan warna ulang tanpa ganti mode.
10. Daemon memvalidasi ulang profil setiap lima detik. Jika LibreOffice membuang
   nilai `Light`/`Dark` saat menulis ulang `registrymodifications.xcu`, nilai
   itu dipasang lagi setelah aplikasi keluar.

### Memilih family ikon

Lihat dulu isi sistem, lalu tulis gaya pilihan ke
`$XDG_CONFIG_HOME/dms-companion/libreoffice-icons.conf`, atau
`~/.config/dms-companion/libreoffice-icons.conf` jika `XDG_CONFIG_HOME` tidak
disetel:

```sh
$ dms-companion libreoffice-icons list
$ mkdir -p ~/.config/dms-companion
$ printf '%s\n' 'family=sukapura' > ~/.config/dms-companion/libreoffice-icons.conf
$ dms-companion libreoffice-icons apply
```

Daftar diambil dari `images_*.zip` di direktori share/config LibreOffice yang
aktif. Nilai tidak peka huruf besar/kecil dan tidak dicek terhadap daftar tetap.
Mode light memakai gaya itu apa adanya. Mode dark mengutamakan `<family>_dark`
jika terpasang, atau `<base>_dark_svg` untuk family SVG; jika tidak ada, gaya
yang dikonfigurasi tetap dipakai. Nama dark eksplisit juga dipakai apa adanya.
File yang tidak ada atau nilai kosong memakai `papirus`; nilai lain dipakai
apa adanya tanpa fallback. Daemon membaca ulang file itu tiap lima detik. Pasang
paket tema ikon LibreOffice yang sesuai dengan family yang dipilih.

Mode `Automatic` bawaan LibreOffice hanya mengenal pasangan terang/gelap
hardcoded miliknya. Mode itu tidak mengganti varian Papirus karena tema ikon
belum punya metadata light/dark yang dikenal LibreOffice. Deteksi tampilannya
juga bisa tetap terang saat DMS gelap, misalnya ketika file settings GTK statis
masih berisi `gtk-application-prefer-dark-theme=false`. Companion menulis nilai
terang/gelap eksplisit, bukan bergantung pada deteksi itu. Yang didukung adalah
LibreOffice native, bukan Flatpak.

Jika `soffice` tidak ada di `PATH`, perintah mencetak `LibreOffice not installed;
skipped`, tidak menulis state, dan keluar dengan status 1. LibreOffice dan paket
tema ikon yang dipilih bersifat opsional. Tutup dan buka ulang LibreOffice
setelah perubahan supaya tema baru tampil.

## Cara kerja reload warna Kitty

DMS menulis `$XDG_CONFIG_HOME/kitty/dank-theme.conf` dan `dank-tabs.conf`, yang
di-include dari `kitty.conf`. Pengawas config Kitty hanya memantau file config
tingkat atas, jadi perubahan file include itu tidak terlihat. `kitty apply`
menyegarkan mtime `kitty.conf` tanpa mengubah isinya; Kitty lalu memuat ulang
config dan membaca warna DMS terbaru.

`kitty daemon` memeriksa `dank-theme.conf` setiap detik dan menyegarkan
`kitty.conf` setiap kali DMS menulis ulang file itu. Jika
`dark-theme.auto.conf` atau `light-theme.auto.conf` ada, daemon memberi peringatan
saat start: auto theme native Kitty diterapkan setelah reload config dan
menimpa warna DMS. Hapus keduanya dari Chezmoi supaya DMS jadi satu-satunya
penguasa warna. Restart Kitty sekali setelah penghapusan: instance yang masih
berjalan menyimpan auto theme lama di memori.

## Cara kerja pengalihan tema Kvantum

`kvantum apply` membaca `dms ipc call theme getMode`. Mode light memilih
`DmsGnomishLight`; mode dark memilih `DmsGnomish`. Perintah menulis
`$XDG_CONFIG_HOME/Kvantum/kvantum.kvconfig`, atau
`~/.config/Kvantum/kvantum.kvconfig` jika `XDG_CONFIG_HOME` tidak disetel. Jika
IPC DMS tidak tersedia, mode diambil dari nilai `[Colors:Window] BackgroundNormal`
di `~/.local/share/color-schemes/DankMatugen.colors`: rata-rata terang berarti
light, jika tidak dark. Tema yang sudah sesuai tidak ditulis ulang.

`kvantum daemon` menerapkan pilihan sekali saat start, lalu memeriksa file warna
yang dihasilkan DMS setiap detik. Setiap penulisan ulang memicu pencarian mode
baru dan memperbarui config hanya jika tema berubah. DMS tetap menguasai palet;
companion hanya mengganti tema SVG light/dark agar tombol tetap kontras.

Kedua direktori tema harus sudah ada. Perintah ini tidak memasang aset tema.
Aplikasi Qt membaca pilihan baru saat diluncurkan; tutup dan buka Kvantum Manager
jika sudah berjalan.

## Sinkron tema greeter

`dms-greeter` (dux-greeter) menyimpan cache-nya di `/var/cache/dms-greeter/`.
Slot per-user `users/<username>/` adalah yang benar-benar dipakai greeter saat
kamu memilih akun, dan `dms-greeter sync` menautkannya ke state DMS live —
tapi hanya saat dijalankan. `dms-companion greeter` menjaga slot itu tetap
segar secara otomatis:

- `greeter sync` menjalankan `dms-greeter sync --profile` sekali. Tidak butuh
  root selama kamu anggota grup `greeter`.
- `greeter daemon` (unit user `dms-companion-greeter.service`) memeriksa input
  tema setiap dua detik — `settings.json`, `session.json`, `dms-colors.json`,
  `customThemeFile` yang dikonfigurasi, direktori frame wallpaper video, dan
  kandidat gambar profil — lalu mengulang sync profil saat ada yang berubah.
  Perubahan tema, wallpaper, dan avatar sampai ke layar login tanpa sync manual.

Ini hanya menyegarkan slot per-user-mu. `dms-greeter sync` (atau `install`)
versi administrator tetap harus dijalankan sekali di awal untuk membuat cache,
konfigurasi greetd, ACL, dan PAM — dan diulang setelah perubahan level sistem
seperti `authselect` atau pembaruan PAM ala `dms-greeter --auth`. Jika
`dms-greeter` belum terpasang, daemon diam dan mulai sinkron begitu binary-nya
muncul.

## Data splash

Halaman Splash menyunting nilai milik companion di
`$XDG_CONFIG_HOME/dms-companion-gui/prefs.conf` dan menampilkan shell Quickshell
aktif sebagai sumber tanpa menulis ulang. Jika shell atau unit user-nya belum
ada, GUI menyalinnya
dari bawaan paket, membuat `~/.config/systemd/user/dms-splash.service`, lalu
mengaktifkannya (diaktifkan ulang setiap GUI dibuka). Setiap kali file shell
terdeteksi berubah, GUI menyalin nilai visualnya — warna, font, logo, judul,
layout, flag versi — ke `prefs.conf`, dijaga penanda mtime `detectedStamp`
agar suntingan GUI berikutnya tidak tertimpa. Dengan begitu splash companion
identik dengan splash terdeteksi. Preferensi splash mendukung empat layout
(`center`, `top`, `bottom`, `brand`), tiga gaya spinner (`arc`, `dots`,
`pulse`), warna indikator bersama untuk spinner dan progress bar, ukuran logo
utama dan footer, serta flag footer versi. Menyimpan atau mereset nilai splash
tidak menulis ulang shell yang sudah ada. Stepper `+`/`−` di halaman keybind
Niri mengubah cooldown workspace Niri di `binds.kdl`.

## Cara kerja autohide panel

Pengaturan panel ada di `$XDG_CONFIG_HOME/dms-companion/panel.conf`: `autohide`,
`fullscreen_only`, `reveal_delay`, `selector`, dan `value`. Nilai awalnya `true`,
`false`, `150` ms, `index`, dan `0`.

```sh
$ dms-companion panel target index 0
$ dms-companion panel delay 300
$ dms-companion panel fullscreen
$ dms-companion panel status
```

Mode dipetakan ke field DMS:

| Perintah | `autoHide` | `hideOnFullscreen` |
| --- | --- | --- |
| `panel enable` | `true` | `true` |
| `panel disable` | `false` | `false` |
| `panel fullscreen` | `false` | `true` |

`enable`, `disable`, `fullscreen`, `delay`, `target`, dan `reload` menyimpan config
lalu menerapkannya. `reveal-corners on|off|status` dan `reveal-corner-size <px>`
(24-1200) menulis `revealCornersOnly` dan `revealCornerSize` ke config bar yang
sama; keduanya baru berpengaruh pada shell DMS yang sudah dipatch mengenali
field tersebut (DMS bawaan mengabaikannya). `reveal-ignore <ids|clear|status>`
menulis `revealIgnoreApps`, daftar substring app id dipisah koma tempat bar
hilang total (tanpa input) saat window yang cocok menutupi layar — mis. VM
fullscreen; window biasa tetap menampilkan panel (shell patch tetap
diperlukan). `suppress on|off|toggle|status`
menulis `revealSuppressed`, override manual yang menyembunyikan bar sepenuhnya
(tanpa input, tanpa hover reveal) tanpa memedulikan aplikasi yang fokus —
cocok untuk keybind saat VM fullscreen.

### Overlay shell yang dipatch

Fitur reveal sudut, abaikan per aplikasi, dan keycap polos memerlukan shell
DMS yang dipatch. `dms-companion shell apply` membangun ulang overlay di
`$XDG_DATA_HOME/dms-shell/companion`: file upstream di-symlink sementara target
patch disegarkan dari `/usr/share/quickshell/dms` lalu dipatch. Perintah ini
juga menulis drop-in `dms.service.d` untuk `DMS_SHELL_DIR` dan me-restart
`dms.service`. `shell status` melaporkan status tiap patch; `shell restore`
mengembalikan file patch menjadi symlink upstream. Jalankan `shell apply`
lagi setelah DMS diperbarui — patch yang gagal berarti patch bawaannya perlu
di-rebase. Jika `$XDG_CONFIG_HOME/dms/settings.json` ada, bar DMS yang
cocok ditambal secara atomik dengan `jq` dan disimpan salinan `.bak`-nya, lalu
menerima `autoHide`, `autoHideDelay`, dan `hideOnFullscreen`. Tanpa file itu, CLI
memakai fallback `dms ipc call bar autoHide|manualHide`; `fullscreen` memakai
`manualHide` karena hide saat fullscreen tetap di `hideOnFullscreen`.

Deteksi hover dan reveal saat fullscreen tetap ada di DMS/QuickShell dan layer
shell. Companion tidak polling kursor, tidak mengirim perintah per-hover, dan
tidak menimpa status fullscreen dari userspace.

## GUI control plane dan splash

Binary `dms-companion-gui` opsional adalah aplikasi Qt 6 / QML dengan sidebar
bergaya Dux, token tema DMS langsung, dan label Bahasa Indonesia, Inggris,
Spanyol, Jepang, serta Mandarin. Binary ini terpisah dari CLI headless dan
menyediakan tujuh halaman:

- **Overview** — mode dan versi DMS, family LibreOffice, daya Bluetooth, dan
  aksi cepat untuk pratinjau splash;
- **Actions** — kontrol start/stop/reload service plus toggle daya Bluetooth;
- **Splash** — editor splash seperti dijelaskan di atas;
- **Panel** — mode autohide, jeda reveal, target, dan posisi bar;
- **Shortcuts** — empat keybind Niri DMS;
- **Inputs** — bind workspace per kompositor (Niri, Sway, Hyprland, MangoWC,
  Scroll, Miracle WM; penulisan lewat `dms keybinds` untuk Niri, Hyprland, dan
  MangoWC) dan cooldown;
- **LibreOffice** — family ikon dan toggle daemon;
- **Status** — status service langsung, versi komponen terpasang (Quickshell,
  Niri, Kitty, Kvantum, BlueZ, Flatpak, LibreOffice), dan log perintah
  persisten di `$XDG_STATE_HOME/dms-companion-gui/commands.log` dengan tombol
  salin dan bersihkan.

Halaman formulir menampung suntingan sebagai draft dan hanya menulis saat
**Simpan**; setiap simpan dan validasi memunculkan toast dalam bahasa GUI.
Tema DMS yang sudah di-resolve di-cache di
`$XDG_CONFIG_HOME/dms-companion-gui/theme.conf` agar jendela langsung tampil
dengan palet benar tanpa kedipan gelap, dan ikon peluncur di-tint ke warna
aksen DMS aktif di `~/.local/share/icons/hicolor/`. GUI tidak pernah menulis
`kvantum.kvconfig` atau file state companion. Peluncur hanya bernama
`Companion`, jendela tanpa dekorasi memakai tombol maksimalkan/pulihkan dan
tutup bergaya DMS, dan tombol pengaturan DMS di sidebar memakai logo Dux
resmi.

Empat pintasan GUI adalah keybind DMS Niri yang ditulis lewat
`dms keybinds set niri`: `spawn dms-companion-gui`,
`spawn dms-companion panel reload`, `spawn dms-companion flatpak-icons apply`,
dan `spawn dms-companion bluetooth toggle`. Tidak ada `shortcuts.conf` khusus
GUI. Shell splash aktif dibaca dari
`~/.config/quickshell/dms-splash/shell.qml`, bisa ditimpa dengan
`DMS_COMPANION_SPLASH_SHELL`. Pilihan splash disimpan ke
`$XDG_CONFIG_HOME/dms-companion-gui/prefs.conf`; shell yang sudah ada tidak
ditulis ulang. Jika shell atau unit user-nya belum ada, GUI menyalin splash dari
paket, membuat `~/.config/systemd/user/dms-splash.service`, lalu
mengaktifkannya. Bind workspace tetap menjadi sumber kebenaran di config
kompositor masing-masing (`~/.config/niri/dms/binds.kdl` untuk Niri); GUI
membuat salinan `.bak` saat menyimpan lalu memvalidasi file.

Paket GUI mensyaratkan DMS dan Quickshell. Nama paket beda antar repo, jadi spec
RPM memakai `dms_provider=dms` dan `quickshell_provider=quickshell` sebagai
nilai awal, sedangkan PKGBUILD memakai `_dms_provider` dan
`_quickshell_provider`. Packager Fedora bisa memakai `--define`; maintainer Arch
bisa menetapkan variabel itu sebelum `makepkg`.

| Variabel | Fungsi |
| --- | --- |
| `DMS_COMPANION_BIN` | Executable CLI yang dipakai GUI |
| `DMS_COMPANION_SPLASH` | Sumber splash bawaan yang disalin saat inisialisasi |
| `DMS_COMPANION_SPLASH_CONFIG` | File preferensi yang disuntikkan ke shell saat pratinjau |
| `DMS_COMPANION_SPLASH_SHELL` | Shell Quickshell aktif yang dibaca GUI |

Paket `dms-companion-gui-splash` dapat memasang splash Quickshell generik dan
`dms-splash.service` yang dihasilkan saat instalasi. `DMS_SPLASH_HOST` mengisi
`ConditionHost` hanya pada unit dari paket. Nilainya boleh hostname atau glob
shell, boleh diawali `!` untuk negasi. Nilai awal `!*` tidak cocok dengan host
mana pun, jadi unit dari paket tetap nonaktif sampai pola host ditetapkan. Splash
dijalankan oleh Quickshell sebelum `dms.service` dan
`WantedBy=graphical-session.target`; proses GUI tidak pernah merendernya. Unit
yang dibuat GUI tidak punya `ConditionHost` dan diaktifkan untuk user saat ini;
paket subpackage dipakai jika safeguard host diperlukan. Pratinjau menjalankan
`quickshell -p` pada salinan sementara yang dimodifikasi sesuai preferensi
terkini; shell aktif tetap utuh.

```sh
$ rpmbuild -ba --with gui --define 'dms_splash_host *MyHost*' \
    ~/rpmbuild/SPECS/dms-companion.spec
$ _dms_splash_host='*MyHost*' makepkg -si
```

## Cara kerja persisten Bluetooth

Sebelum greeter, unit root memanggil `apply-saved`. Perintah ini memilih file
`/home/*/.local/state/bluetooth/power` terbaru yang berupa file biasa, menunggu
BlueZ melaporkan daya adapter, lalu menerapkan `true` atau `false` dengan maksimal
lima kali percobaan. Ini menutup celah ketika adapter masih mengikuti nilai sesi
sebelumnya sampai user login.

Setelah login, daemon Bluetooth user tetap membaca
`$XDG_STATE_HOME/bluetooth/power` dan menerapkan nilainya. Selanjutnya daemon
memantau perubahan `Powered` di BlueZ dan menulisnya kembali, sehingga toggle
dari control center DMS, Blueman, atau `bluetoothctl` tetap tersimpan saat login
berikutnya. Perubahan sintetis diabaikan selama lima detik setelah daemon start,
sinyal suspend/resume, dan peristiwa tambah/hapus adapter; nilai tersimpan
dipasang kembali, bukan menganggap auto power-on BlueZ sebagai toggle user.
Daemon menunggu adapter `hciN` mana pun.

`dms-companion bluetooth toggle` membalik daya pada adapter `hciN` bernomor
terendah, atau memakai state tersimpan jika tidak ada adapter. Saat mengaktifkan
dan rfkill sedang soft-blocked, perintah memanggil `pkexec` untuk membuka blokir
dan menghapus blokir tersimpan systemd, lalu menunggu adapter maksimal 15 detik.
Tanpa adapter, mematikan daya menyimpan `false` dan keluar 0; mengaktifkan daya
keluar 1.

`dms-companion bluetooth root-fix` adalah operasi root sekali pakai. Perintah
ini memask `systemd-rfkill.socket` dan `systemd-rfkill.service`, menetapkan
`AutoEnable=false` di `/etc/bluetooth/main.conf`, merestart Bluetooth, dan
membersihkan blokir rfkill tersimpan. Unit systemd awal tetap memulihkan daya
tersimpan saat boot, jadi auto-enable hanya akan menimpa preferensi mati setelah
resume. Jalankan hanya jika adapter kembali terblokir setelah reboot.

## Migrasi dari skrip lama

Ganti path absolut pada bind kompositor dan unit drop-in:

| Skrip lama di `~/.local/bin` | Pengganti |
| --- | --- |
| `niri-cycle-workspace.sh` | `dms-companion workspace next\|prev` |
| `papirus-flatpak.sh` | `dms-companion flatpak-icons apply` |
| `dms-flatpak-icons.sh` | `dms-companion flatpak-icons daemon` |
| Daemon sinkron palet ikon Papirus | `dms-companion papirus-icons daemon` |
| `sync-kvantum-mode.sh` + `dms-kvantum-mode.path` | `dms-companion kvantum daemon` |
| `bluetooth-state.sh` | `dms-companion bluetooth daemon` |
| `bluetooth-toggle.sh` | `dms-companion bluetooth toggle` |
| `bluetooth-root-fix.sh` | `dms-companion bluetooth root-fix` |

Lalu nonaktifkan service lama:

```sh
$ systemctl --user disable --now dms-flatpak-icons.service bluetooth-state.service dms-kvantum-mode.path
```

Instalasi tidak mengubah config kompositor atau DMS dan tidak menghapus skrip
lama. Rollback berarti mengembalikan path bind lalu mengaktifkan kembali unit
lama.

## File state dan rollback

| File | Fungsi |
| --- | --- |
| `$XDG_CONFIG_HOME/dms-companion/libreoffice-icons.conf` | Family ikon LibreOffice opsional |
| `$XDG_CONFIG_HOME/dms-companion/panel.conf` | Autohide panel, mode fullscreen saja, jeda reveal, pemilih dan nilai bar |
| `~/.config/niri/dms/binds.kdl` | Keybind DMS yang disunting GUI |
| `~/.config/quickshell/dms-splash/shell.qml` | Shell splash aktif; hanya dibuat GUI jika belum ada |
| `$XDG_CONFIG_HOME/dms-companion-gui/prefs.conf` | Pilihan splash yang disunting GUI |
| `$XDG_CONFIG_HOME/dms-companion-gui/theme.conf` | Cache palet tema DMS untuk startup GUI instan |
| `$XDG_STATE_HOME/dms-companion-gui/commands.log` | Log perintah GUI yang persisten |
| `$XDG_CONFIG_HOME/Kvantum/kvantum.kvconfig` | Tema Kvantum yang dipilih |
| `$XDG_STATE_HOME/dms-flatpak-icons` | Pasangan `mode:theme` terakhir |
| `$XDG_STATE_HOME/dms-papirus-icons` | Nama tema Papirus hasil dan sidik jari palet |
| `$XDG_STATE_HOME/dms-libreoffice-icons` | State `mode:style:theme-v5:<sidik jari palet>` terakhir |
| `$XDG_STATE_HOME/dms-libreoffice-icons.pending` | Perubahan ikon/tema yang menunggu LibreOffice keluar |
| `$XDG_STATE_HOME/bluetooth/power` | Nilai daya adapter terakhir |

Path Flatpak dan Bluetooth sama dengan skrip lama. Untuk rollback:

1. Hentikan dan nonaktifkan unit baru.
2. Kembalikan path skrip lama di binds Niri.
3. Aktifkan lagi `dms-flatpak-icons.service` dan `bluetooth-state.service`.

Instalasi atau uninstall tidak menimpa file config apa pun.

## Troubleshooting

| Gejala | Yang dicek |
| --- | --- |
| Workspace tidak berpindah | Deteksi kompositor (`NIRI_SOCKET`, `HYPRLAND_INSTANCE_SIGNATURE`, `SWAYSOCK`/`I3SOCK`, `MIRACLESOCK`, `MANGO_INSTANCE_SIGNATURE`, atau proses yang berjalan), tool IPC yang cocok (`niri`, `hyprctl`, `swaymsg`/`scrollmsg`/`i3-msg`/`miracle-msg`), dan ketersediaan `jq` |
| Ikon Flatpak tidak berubah | Theme DMS bukan `"System Default"`; hasil `flatpak list --app`; log daemon |
| Ikon berubah di host tapi tidak di satu app | App dipasang setelah sinkron terakhir; jalankan `flatpak-icons apply` |
| Folder Papirus tetap memakai warna lama | `dms-companion-papirus-icons.service` aktif; `~/.local/share/icons/Papirus-Dark-DMS/index.theme` dan tema light pasangannya ada; `dms-companion papirus-icons apply` selesai tanpa error |
| Warna folder Papirus tidak cocok dengan DMS | `iconThemeDark`/`iconThemeLight` DMS menunjuk ke nama `-DMS` hasil generator; file palet `DankMatugenDark.colors` dan `DankMatugenLight.colors` ada; cek `$XDG_STATE_HOME/dms-papirus-icons` |
| Ikon Papirus tampak tidak berubah setelah ganti palet | `dms-companion-papirus-icons.service` aktif; `dms-companion papirus-icons apply` selesai; cek sidik jari di `$XDG_STATE_HOME/dms-papirus-icons` terhadap file palet |
| Tema sumber Papirus tidak ditemukan | Pasang `papirus-icon-theme`, atau arahkan `DMS_PAPIRUS_SOURCE_ROOT` ke direktori yang berisi `Papirus-Dark` dan `Papirus-Light` |
| Ikon atau tema LibreOffice tidak pernah berubah | `soffice` terpasang; paket tema ikon untuk family terpilih terpasang; `dms-companion-libreoffice-icons.service` aktif; cek `SymbolStyle`, `ApplicationAppearance`, dan `CurrentColorScheme` di `registrymodifications.xcu` |
| LibreOffice tetap terang saat mode gelap | Cek `ApplicationAppearance=2` dan `COLOR_SCHEME_LIBREOFFICE_DARK`; tutup dan buka ulang LibreOffice setelah perubahan |
| Warna LibreOffice tidak mengikuti skema | Cek `~/.local/share/color-schemes/DankMatugen.colors` dan sidik jari palet di `$XDG_STATE_HOME/dms-libreoffice-icons`; tutup dan buka ulang LibreOffice |
| Penggaris atau area di belakang halaman jadi terang saat mode gelap | Cek nilai `Light`/`Dark` `BaseColor`/`AppBackground` sebesar `1776411`/`3289135` pada `COLOR_SCHEME_LIBREOFFICE_DARK`; tutup dan buka ulang LibreOffice setelah perubahan |
| LibreOffice memakai family salah | Cek `family=` di `~/.config/dms-companion/libreoffice-icons.conf`; jalankan `libreoffice-icons list` untuk melihat gaya yang terpasang |
| Ikon atau tema LibreOffice berubah setelah aplikasi ditutup | Memang demikian: perubahan profil ditunda saat `soffice.bin` masih berjalan |
| Kitty tetap gelap setelah DMS beralih ke terang | `dms-companion-kitty.service` aktif; auto theme native sudah dihapus dari Chezmoi; Kitty sudah direstart sekali setelah penghapusan; `kitten @ get-colors` di dalam Kitty menampilkan background DMS |
| Tombol Kvantum kehilangan kontras atau tetap di satu tema | `dms-companion-kvantum.service` aktif; `DmsGnomish` dan `DmsGnomishLight` terpasang; cek `~/.config/Kvantum/kvantum.kvconfig`; tutup dan buka ulang aplikasi Qt |
| Daya Bluetooth salah di greeter | Unit sistem awal aktif; file `/home/*/.local/state/bluetooth/power` terbaru berisi `true` atau `false`; cek `journalctl -u dms-companion-bluetooth-early.service` |
| Daya Bluetooth reset setelah login | Daemon Bluetooth user aktif; isi `$XDG_STATE_HOME/bluetooth/power` adalah `true` atau `false` |
| Prompt `pkexec` dibatalkan | Toggle keluar status 1; state tidak ditulis |
| Tidak ada adapter `hciN` | Jalankan `dms-companion bluetooth root-fix` sekali, lalu ulangi toggle |
| Autohide panel tidak diterapkan | `dms-companion panel status`; ketersediaan `jq`; pemilih bar di `settings.json`; log fallback |
| Splash tidak pernah muncul | `systemctl --user status dms-splash.service`; `ConditionHost` unit dari paket versus hostname (unit hasil GUI tidak punya safeguard host); QuickShell terpasang dan sesi grafis aktif |
| GUI melaporkan CLI tidak ada | `DMS_COMPANION_BIN`, direktori GUI, atau `/usr/bin/dms-companion` harus menunjuk ke executable |

## Build dan test

```sh
$ make
$ make test
$ make gui
$ make test-gui
```

Test terdiri dari unit test C untuk logika keputusan dan smoke test shell
dengan stub `niri`, `dms`, `soffice`, dan `gdbus`. Smoke test GUI memuat pohon
QML secara offscreen lalu keluar. Test tidak mengubah state DMS, Flatpak,
LibreOffice, atau Bluetooth yang sebenarnya.

## Arsitektur yang didukung

Paket ditargetkan untuk `x86_64` dan `aarch64`. Spec RPM menyatakan
`ExclusiveArch: x86_64 aarch64`, dan PKGBUILD mencantumkan keduanya. Build
aarch64 dilakukan di chroot Copr aarch64 atau di host aarch64; sumber C bersifat
portable, tapi workspace x86_64 ini tidak melakukan cross-compile.

## Alasan desain

Binary memanggil tool desktop yang sudah ada lewat `execvp`, bukan
mengimplementasikan ulang klien D-Bus, JSON, atau Flatpak. Logika murni ada di
`src/core.c`; penanganan proses ada di `src/main.c`. Pemisahan ini membuat
logika bisa diuji tanpa sesi desktop aktif. GUI Qt/QML adalah binary terpisah:
GUI memanggil CLI ini melalui `QProcess` dan tidak berisi logika state runtime
sendiri.

## Kredit

| Logo | Proyek | Digunakan untuk |
| --- | --- | --- |
| <img src="https://raw.githubusercontent.com/niri-wm/niri/main/docs/wiki/logo/niri-logo.svg" alt="Logo Niri" width="96"> | [Niri](https://github.com/niri-wm/niri) | IPC workspace dan keybind |
| <img src="https://raw.githubusercontent.com/duxlabs-dev/dux-shell/master/assets/duxlogo.svg" alt="Logo Dux Shell" width="96"> | [Dux Shell](https://github.com/duxlabs-dev/dux-shell) | Integrasi desktop DMS |

Logo kredit dimuat dari URL upstream. Paket GUI memasang ikon peluncur abu-abu
tanpa bingkai yang diadaptasi dari marka Dux Shell, lengkap dengan pemberitahuan
di `ICON-NOTICE.md`; Dux Labs tidak berafiliasi dengan proyek ini.
