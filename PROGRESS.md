# Progress

## 2026-12-12: Project created with the Entrogic design system

The project folder was empty at the start of this work; the only existing
EntroTransfer code was the `entro-transfer.sh` shell script. A new native
C++20 / Qt 6 Widgets project was created.

### Done

- **Branding assets** (`assets/branding/`): Entrogic logo redrawn as vectors from
  the supplied image; light and dark logo variants, light and dark symbols,
  application icon as SVG, 512 px PNG and Windows ICO, Linux hicolor PNG sizes,
  `.desktop` file and Windows `.rc`. `tools/generate_assets.py` regenerates rasters.
- **Design tokens** (`assets/themes/tokens.json`): brand palette (red, black,
  white, grays; no teal), semantic colors for dark and light, spacing, radius,
  sizes, typography.
- **Theme system** (`src/ui/themes/`): `DesignTokens` and `ThemeManager` with
  `QPalette` + QSS, Light / Dark / System modes, Dark default, live OS
  following, persisted choice. QSS files use token placeholders only.
- **Icons**: 29 line SVG icons with a theme-aware icon engine.
- **Application shell**: main window, navigation sidebar, toolbar, status bar;
  Servers page (profile cards, add / edit / delete, connection test), Files page
  (local explorer, upload bar, context menu), Transfers page (queue with red
  progress, history tab), Settings page (appearance, transfer options, about),
  About dialog with "By Entrogic".
- **Core**: server profile store compatible with the shell script's JSON,
  sequential `rsync`-over-`ssh` upload queue with progress parsing and cancel,
  transfer history log.
- **Tests** (`tests/`): tokens match the brand specification, WCAG contrast,
  no hardcoded colors or sizes in QSS or UI sources, stylesheet resolves fully,
  palette, mode switching and persistence, assets valid, profile store, command
  lines, progress parsing, queue behavior, main window renders in both themes.
- **Packaging**: Arch `PKGBUILD` (`packaging/arch/`), Windows build script with
  `windeployqt` and an Inno Setup installer script (`packaging/windows/`).
- **Docs**: `docs/DESIGN_SYSTEM.md`, `README.md`.

### Verification status

Checked on Arch Linux with Qt 6.12.1, CMake 4.5.1 and GCC:

- Release build with `-Wall -Wextra -Wpedantic`: no errors, no warnings.
- `ctest`: both suites pass (`tst_theme` 15 checks, `tst_core` 12 checks).
- Every page and dialog rendered in dark and light with
  `entrotransfer --screenshots` (offscreen) and reviewed; images are in
  `docs/screenshots/`.

Not checked: a real upload to a live server, the System theme following a real
desktop's light/dark switch, and the app on a physical display (all rendering
so far was offscreen).

### Not done yet

- Remote (SFTP) file browsing and downloads. The app uploads only, like the
  original script.
- Inter font files are not bundled; the app uses an installed Inter or the
  fallback fonts. See `assets/fonts/README.md`.
- Password and passphrase prompts, and first-connection host key confirmation.
- The Windows build, the installer and the Arch package have not been built yet.
- Windows has no bundled `rsync`; uploads there need rsync and ssh on `PATH`.
