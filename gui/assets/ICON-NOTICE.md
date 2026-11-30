# GUI icon notice

`dms-companion-gui.svg` and its PNG renders adapt the Dux Shell application
mark under its MIT license. The launcher is unofficial and belongs to this
companion app, not to Dux Labs.

- Source: <https://github.com/duxlabs-dev/dux-shell/blob/master/assets/dev.duxlabs.shell.svg>
- Upstream license: MIT
- Upstream copyright: Copyright (c) 2025 Avenge Media LLC

Changes made in this project: the source is `gui/assets/Dux without border.svg`,
so the circular frame is omitted. The borderless mark is gray only (no brand
purple), with no plus badge. The SVG is shipped under this project's icon name
and rendered to PNG at the sizes used by the desktop entry. Per the FreeDesktop
icon theme spec, it is installed in `hicolor/scalable/apps` as
`dms-companion-gui.svg` and in the 256/512 PNG theme directories under the same
icon name. The desktop entry uses `Icon=dms-companion-gui` with no path or
extension.

Dux Labs is not affiliated with this project. No endorsement is implied.

## Upstream MIT license

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

## In-app icons

In-app glyphs are shipped as monochrome SVGs. Upstream colors are replaced by
black or black alpha; Qt applies the active theme's foreground color at
runtime. No brand purple is baked into the assets.

### Material Icons

Generic and system glyphs come from Google Material Icons:

- Upstream: <https://github.com/google/material-design-icons>
- License: Apache License 2.0; full text in `licenses/MATERIAL-LICENSE.txt`
- Icons used: `image/flash_on`, `navigation/arrow_back`,
  `hardware/keyboard_command_key`, `action/done`, `navigation/chevron_right`,
  `navigation/close` (clear), `navigation/expand_more`,
  `hardware/keyboard`, `action/language`, `action/dashboard`,
  `action/view_module`, `action/autorenew`, `action/search`,
  `image/auto_awesome`, `action/info`, `maps/label`, `device/bluetooth`

Changes made in this project: upstream SVGs are recolored to black and their
source paths are recorded in a comment at the top of each file.

### Material Symbols Rounded (window controls)

The maximize, restore, close, and DMS-theme palette glyphs are the exact
outlines used by Dux DMS: the `fullscreen`, `fullscreen_exit`, `close`, and
`palette` ligatures from the Material Symbols Rounded variable font bundled
with DMS. Outlines were extracted at `FILL=0 GRAD=-25 opsz=24 wght=400`, the
axes DMS uses in dark mode, and shipped as black monochrome SVGs.

- Upstream: <https://github.com/google/material-design-icons>
- Bundled source: `DCommon/assets/fonts/material-design-icons/variablefont/`
  in Dux DMS
- License: Apache License 2.0; full text in `licenses/MATERIAL-LICENSE.txt`

### Papirus Icon Theme

LibreOffice and Kvantum glyphs come from Papirus:

- Upstream: <https://github.com/PapirusDevelopmentTeam/papirus-icon-theme>
- License: GPL-3.0; full text in `licenses/PAPIRUS-LICENSE.txt`
- Icons used: `Papirus/24x24/apps/libreoffice-main.svg`,
  `Papirus/24x24/apps/kvantum.svg`

Changes made in this project: upstream colors are replaced with black alpha,
the Kvantum letter is an `evenodd` cutout instead of an SVG mask because Qt5 SVG
does not support masks, and source paths are recorded in a comment at the top
of each file.

### Dashboard Icons

The Flatpak glyph comes from Dashboard Icons:

- Upstream: <https://cdn.jsdelivr.net/gh/homarr-labs/dashboard-icons/svg/flatpak.svg>
- License: Apache License 2.0; full text in `licenses/DASHBOARD-LICENSE.txt`

Changes made in this project: the upstream blue is replaced with black.

### Simple Icons (Kitty)

The Kitty glyph comes from Simple Icons:

- Upstream: <https://cdn.simpleicons.org/kitty/000000>
- Artwork license: GPL-3.0-only; collection license: CC0-1.0. Full GPL-3.0 text
  and attribution are in `licenses/SIMPLEICONS-KITTY-LICENSE.txt`.
- The Kitty brand mark remains owned by its owner.

Changes made in this project: the upstream SVG is shipped with a source comment
and no color change.
