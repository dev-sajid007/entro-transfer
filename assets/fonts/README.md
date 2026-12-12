# Bundled fonts

EntroTransfer uses **Inter** as its UI typeface. Inter is licensed under the
SIL Open Font License 1.1, which permits bundling and redistribution.

Drop the Inter font files here (for example `InterVariable.ttf` and
`InterVariable-Italic.ttf`, from https://github.com/rsms/inter/releases)
together with its `LICENSE.txt`. Any `*.ttf` / `*.otf` in this folder is
embedded into the Qt resource system at build time under `:/fonts` and
registered with `QFontDatabase` on startup by `ThemeManager`.

When no font file is bundled, the application falls back to an installed
Inter, then to the platform sans-serif fonts listed in
`assets/themes/tokens.json` (`font.family`).
