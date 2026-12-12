# EntroTransfer Design System

EntroTransfer is a native C++20 / Qt 6 Widgets application by **Entrogic**. Its
interface follows the Entrogic identity: black, white and neutral grays, with
red as the single accent. This document describes the brand, the tokens, the
component styles and the code that applies them.

## 1. Brand identity

| Item | Value |
| --- | --- |
| Application name | **EntroTransfer** |
| Attribution | **By Entrogic** (sidebar brand block, Settings, About dialog) |
| Character | Premium native developer tool: modern industrial, monochrome surfaces, red highlights |

Rules:

- Red is an accent. It marks the primary action, progress, focus and the
  current selection. It is never a page or panel background.
- Green means success or a live connection, and nothing else.
- No gradients, no emojis, no drop shadows. Depth comes from tone and 1 px borders.
- Corners are rounded between 4 and 8 px.
- Icons are monochrome line SVGs tinted from the tokens.

### Logo assets

The official logo was supplied as a raster image. The vector files in
`assets/branding/` were redrawn from it by measuring its edges, so proportions
and geometry match the original.

| File | Use |
| --- | --- |
| `logo-light.svg` | Full logo (symbol + ENTROGIC wordmark) for **light** backgrounds: black ink |
| `logo-dark.svg` | Full logo for **dark** backgrounds: white ink |
| `symbol-light.svg`, `symbol-dark.svg` | Symbol only, transparent, for light / dark backgrounds |
| `app-icon.svg` | Application icon: white symbol and red diamond on a Primary Black tile |
| `app-icon.png` | 512 px raster of the icon (Linux, window icon fallback) |
| `app-icon.ico` | Windows icon with 16, 24, 32, 48, 64, 128 and 256 px entries |

The red diamond is always `#E31B23`. Do not recolor, stretch, rotate or add
effects to the logo. Keep clear space of at least the diamond's height around it.

Raster files are generated, not edited by hand:

```bash
python3 tools/generate_assets.py
```

This needs `rsvg-convert` and Pillow, and also writes the Linux hicolor sizes to
`packaging/linux/icons/`.

## 2. Color

### Brand palette

| Token | Hex | Role |
| --- | --- | --- |
| `brand.accent` | `#E31B23` | Primary accent |
| `brand.accentHover` | `#C9151C` | Accent, hover |
| `brand.accentPressed` | `#A91017` | Accent, pressed |
| `brand.black` | `#080808` | Primary Black |
| `brand.white` | `#FFFFFF` | Pure White |
| `brand.success` | `#22C55E` | Success, connected |
| `brand.warning` | `#F59E0B` | Warning |

### Semantic colors

Widgets never use brand colors directly. They use semantic tokens, which each
theme maps to a value.

| Token | Dark | Light | Used for |
| --- | --- | --- | --- |
| `bg` | `#101010` | `#FFFFFF` | Window and page background |
| `surface` | `#181818` | `#F5F5F5` | Cards, buttons, alternate rows |
| `elevated` | `#232323` | `#FFFFFF` | Menus, popups |
| `sidebar` | `#080808` | `#FFFFFF` | Navigation sidebar |
| `header` | `#181818` | `#FFFFFF` | Table headers, status bar |
| `inputBg` | `#101010` | `#FFFFFF` | Text fields |
| `border` | `#303030` | `#E5E5E5` | Hairlines, control outlines |
| `borderStrong` | `#454545` | `#CFCFCF` | Hover outlines, popup outlines |
| `hover` / `pressed` | `#232323` / `#2C2C2C` | `#EBEBEB` / `#E0E0E0` | Neutral interaction states |
| `text` | `#F5F5F5` | `#080808` | Primary text |
| `textSecondary` | `#A3A3A3` | `#737373` | Labels, captions, headers |
| `textMuted` | `#737373` | `#8C8C8C` | Placeholders, decorative icons |
| `textDisabled` | `#5C5C5C` | `#B0B0B0` | Disabled text |
| `accent`, `accentHover`, `accentPressed` | brand | brand | Primary buttons, progress, focus |
| `accentSubtle` | `#3D191A` | `#FCE8E9` | Selected rows, checked navigation item |
| `onAccent` | `#FFFFFF` | `#FFFFFF` | Text on red |
| `danger` | `#F2555B` | `#C9151C` | Error and destructive text and icons |
| `success` / `successText` | `#22C55E` | `#22C55E` / `#15803D` | Success fills / success text |
| `warning` / `warningText` | `#F59E0B` | `#F59E0B` / `#B45309` | Warning fills / warning text |

The full list is in `assets/themes/tokens.json`.

### Accessibility decisions

Three values differ from the raw brand list so that text stays readable. Each
is checked by a unit test (`tests/tst_theme.cpp`, WCAG AA).

- **Secondary text in dark mode is `#A3A3A3`.** The brand gray `#737373` reaches
  only about 4:1 on `#101010`. It is still used in dark mode, as `textMuted`,
  for placeholders and decorative icons, and it is the secondary text color in
  light mode.
- **Error text in dark mode is `#F2555B`**, a lighter tint of the brand red.
  `#E31B23` text on dark surfaces is below 4.5:1. Filled red buttons keep the
  exact brand red.
- **Success and warning text in light mode use darker shades** (`#15803D`,
  `#B45309`). The brand green and amber are kept for fills and icons on dark.

In light mode, `#737373` on the `#F5F5F5` surface is 4.35:1, so secondary text
is only placed on white there: the sidebar, table headers, status bar and cards
are white with a border.

### Red: primary versus destructive

Red filled buttons always mean "the main action here". Destructive actions are
told apart by shape, icon and wording, not by color alone:

| | Primary action | Destructive action |
| --- | --- | --- |
| Style | Filled red, white text | Outlined, transparent, error-colored text |
| Icon | Optional action icon | Always an error or trash icon |
| Label | The action ("Add server", "Upload") | Names what is lost ("Delete server") |
| Confirmation | None | Dialog with a warning icon; Cancel is the default button |

## 3. Typography

- Family: **Inter**, then `Segoe UI`, `Noto Sans`, `Cantarell`, `Helvetica Neue`,
  `Arial`, the platform sans-serif.
- Monospace (paths, hosts): `JetBrains Mono`, `Cascadia Mono`, `DejaVu Sans Mono`, `Consolas`.
- Inter is under the SIL Open Font License 1.1. Font files placed in
  `assets/fonts/` are embedded and loaded at startup; see `assets/fonts/README.md`.
  Without them the app uses an installed Inter or the next fallback.

| Token | Size | Typical use |
| --- | --- | --- |
| `font.size.xs` | 11 px | Overlines, byline |
| `font.size.sm` | 12 px | Captions, table headers, status bar, tooltips |
| `font.size.md` | 13 px | Body, controls (base font) |
| `font.size.lg` | 15 px | Section headings, dialog titles, app name |
| `font.size.xl` | 18 px | Page titles |
| `font.size.xxl` | 22 px | Reserved for hero text |

Weights: `regular` 400 (body), `medium` 500 (buttons, navigation, tabs),
`semibold` 600 (titles, headers, primary buttons).

Label roles set with `makeLabel(text, role)`: `title`, `heading`, `subheading`,
`secondary`, `caption`, `overline`, `mono`, `error`, `dialogTitle`.

Sizes are logical pixels. Qt scales them by the screen's device pixel ratio, and
all icons and logos are vectors, so the interface stays sharp on high-DPI displays.

## 4. Spacing, radius and size

| Scale | Values |
| --- | --- |
| Spacing `space.0`–`space.6` | 0, 4, 8, 12, 16, 24, 32 px (4 px grid) |
| Radius | `sm` 4 px (tool buttons, menu items), `md` 6 px (buttons, inputs, views), `lg` 8 px (cards) |
| Control heights | `controlSm` 24, `controlMd` 30, `controlLg` 36 px |
| Chrome | `toolbar` 44, `sidebar` 208, `navItem` 34, `row` 28, `header` 30, `statusBar` 26 px |
| Details | `border` 1, `icon` 16, `iconLg` 20, `scrollbar` 10, `progress` 6 px |

## 5. Components

All rules live in `assets/themes/base.qss`.

| Component | Style |
| --- | --- |
| Main window | `bg` background; sidebar, toolbar, page, status bar |
| Navigation sidebar | `sidebar` background. Items are 34 px rows; the current item has a 2 px red bar on the left and an `accentSubtle` fill |
| Toolbar | 44 px, flat, bottom hairline; text-beside-icon tool buttons with 4 px radius |
| Buttons | Default: `surface` with border. `primary`: filled red, white text. `danger`: outlined, error text. `ghost`: transparent until hovered |
| Input fields | `inputBg`, 1 px border, 6 px radius; border turns red-accent on focus, `danger` when invalid |
| Dropdown menus | Same as inputs; popup on `elevated` with `accentSubtle` selection |
| Check boxes, radio buttons | 16 px indicators; checked state filled red |
| File explorer, tree and table views | 28 px rows, hover `hover`, **selection `accentSubtle`** with normal text color; chevron branch icons |
| Table headers | `header` background, 12 px semibold `textSecondary` |
| Context menus | `elevated`, 6 px radius, 4 px item radius, `accentSubtle` highlight; destructive entries carry a `danger` icon |
| Dialogs | `bg` background, 24 px padding, title in `dialogTitle`, primary button on the right, inline error row with an error icon |
| Transfer queue | Table with a custom progress cell: 6 px track, **red fill** while active, green when complete, gray when cancelled |
| Progress bars | `QProgressBar`: 6 px `progressTrack` with a red chunk |
| Scrollbars | 10 px, no arrows, rounded neutral handle that darkens on hover |
| Tabs | Text tabs with a 2 px red underline on the current tab |
| Status bar | 26 px, `header` background; shows the selected server and connection state (green only when connected), active transfers and the theme |
| Tooltips | `tooltipBg`, 12 px text, 4 px radius |
| Server profile cards | `surface` card, 8 px radius; selected card has a red border; status line with icon and text |
| Settings pages | Titled sections, each a card with hairline-separated rows |

Interaction states are consistent across components: hover uses `hover` or a
stronger border, pressed uses `pressed`, keyboard focus shows a red (or, on red
buttons, high-contrast) border, disabled uses `textDisabled`.

### Keyboard

| Shortcut | Action |
| --- | --- |
| Ctrl+1 … Ctrl+4 | Servers, Files, Transfers, Settings |
| Ctrl+N | Add server |
| Ctrl+U | Upload selection |
| Ctrl+T | Test connection |
| F5 | Refresh |
| Enter / Space, F2, Delete on a server card | Select, edit, delete |
| Alt+Up | Parent folder |

Every icon-only button has a tooltip and an accessible name.

## 6. Theme system

Three modes: **Dark** (default on first run), **Light** and **System**. System
follows `QStyleHints::colorScheme()` and updates live when the OS setting
changes; if the platform reports no preference, Dark is used. The choice is
saved in `QSettings` under `appearance/theme`.

Users change it in Settings → Appearance or with the toolbar theme button.

### Architecture

```
assets/
├── branding/      logo-light.svg, logo-dark.svg, symbol-*.svg, app-icon.{svg,png,ico}
├── icons/         monochrome 24 px line icons, drawn in #000000
├── fonts/         optional bundled Inter (see README.md)
└── themes/
    ├── tokens.json   single source of truth
    ├── base.qss      all component rules, shared by both themes
    ├── dark.qss      dark-only overrides
    └── light.qss     light-only overrides

src/ui/themes/
├── DesignTokens.{hpp,cpp}   loads and validates tokens.json
└── ThemeManager.{hpp,cpp}   palette, stylesheet, mode switching, persistence
src/ui/Icons.{hpp,cpp}       theme-aware SVG icon engine
src/ui/Widgets.{hpp,cpp}     makeLabel, makeButton, makeCard, IconLabel, BrandLogo
```

All assets are embedded with the Qt Resource System (`qt_add_resources` in
`CMakeLists.txt`) under `:/branding`, `:/icons`, `:/themes` and `:/fonts`.

How a theme is applied:

1. `DesignTokens` parses `:/themes/tokens.json`. It rejects invalid colors and
   any color key that exists in one theme but not the other.
2. `ThemeManager::buildPalette()` creates the `QPalette` from the tokens.
3. `ThemeManager::buildStyleSheet()` concatenates `base.qss` and the theme
   override file, then replaces every `{{group.key}}` placeholder with the token
   value. `{{icon.NAME.COLORKEY}}` placeholders become paths to tinted copies of
   the SVG icon, written to the user's cache directory.
4. The palette and stylesheet are set on `QApplication`, and
   `themeChanged(Theme)` is emitted for custom-painted widgets.

### Rules for contributors

- **Never write a color, size or font in a widget.** No `QColor("#...")`, no
  `Qt::red`, no `widget->setStyleSheet(...)`. Tests fail the build if these
  appear under `src/ui/` or if a `.qss` file contains a literal color or pixel value.
- Need a new value? Add it to `tokens.json` (both themes for colors), then use it.
- In C++: `T().space(3)`, `T().size("row")`, `ThemeManager::instance().color("accent")`.
- In QSS: `{{color.accent}}`, `{{space.3}}`, `{{radius.md}}`, `{{font.size.sm}}`.
- Icons: `Icons::get("upload", "text")`. They recolor themselves on theme change.
- Variants and states are QSS properties: `variant` on buttons, `role` on labels,
  `card` / `selected` on frames, `status` on status labels, `nav` on sidebar
  buttons. Change them at runtime with `setStyleProperty()`.

### Reviewing both themes

```bash
QT_QPA_PLATFORM=offscreen ./build/entrotransfer --screenshots screenshots
```

renders every page and dialog in dark and light with sample data.
