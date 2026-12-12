#!/usr/bin/env python3
"""Regenerates the raster branding assets from assets/branding/app-icon.svg.

Outputs:
  assets/branding/app-icon.png      512 px, transparent corners
  assets/branding/app-icon.ico      Windows icon (16-256 px)
  packaging/linux/icons/<size>.png  hicolor theme sizes

Requires `rsvg-convert` (librsvg) and Pillow:  pip install pillow
"""
import pathlib
import subprocess
import sys

from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
SVG = ROOT / "assets/branding/app-icon.svg"
LINUX_SIZES = [16, 24, 32, 48, 64, 128, 256, 512]
ICO_SIZES = [16, 24, 32, 48, 64, 128, 256]


def render(size: int, target: pathlib.Path) -> None:
    target.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["rsvg-convert", "-w", str(size), "-h", str(size), str(SVG), "-o", str(target)], check=True)


def main() -> int:
    icons = ROOT / "packaging/linux/icons"
    for size in LINUX_SIZES:
        render(size, icons / f"{size}.png")
    (ROOT / "assets/branding/app-icon.png").write_bytes((icons / "512.png").read_bytes())

    # Each ICO entry is rendered from the vector at its own size, not downscaled.
    frames = [Image.open(icons / f"{s}.png").convert("RGBA") for s in ICO_SIZES]
    frames[-1].save(ROOT / "assets/branding/app-icon.ico", format="ICO",
                    sizes=[(s, s) for s in ICO_SIZES], append_images=frames[:-1])
    print("Generated PNG and ICO assets from", SVG.relative_to(ROOT))
    return 0


if __name__ == "__main__":
    sys.exit(main())
