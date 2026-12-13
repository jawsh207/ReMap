#!/usr/bin/env python3
"""Write the ReMap art into the desktop and iOS icon files.

The two source files are docs/badges/icon-light.png and icon-dark.png.
Package ids, file names and installed icon names stay as they are.
"""
import base64
import struct
from io import BytesIO
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
LIGHT = ROOT / "docs/badges/icon-light.png"
DARK = ROOT / "docs/badges/icon-dark.png"
LIGHT_BG = (243, 241, 234)
DARK_BG = (34, 38, 50)

ICO_SIZES = (16, 24, 32, 48, 64, 128, 256)
ICNS_TYPES = {
    16: b"icp4",
    32: b"icp5",
    64: b"icp6",
    128: b"ic07",
    256: b"ic08",
    512: b"ic09",
    1024: b"ic10",
}


def square(src, size, bg):
    """Return an opaque, square image of the art on the tile colour."""
    art = Image.open(src).convert("RGBA").resize((size, size), Image.LANCZOS)
    canvas = Image.new("RGB", (size, size), bg)
    canvas.paste(art, (0, 0), art)
    return canvas


def write_ico(out, src, bg):
    square(src, max(ICO_SIZES), bg).save(
        out, format="ICO", sizes=[(s, s) for s in ICO_SIZES]
    )


def write_icns(out, src, bg):
    body = b""
    for size, kind in ICNS_TYPES.items():
        buf = BytesIO()
        square(src, size, bg).save(buf, format="PNG")
        data = buf.getvalue()
        body += kind + struct.pack(">I", len(data) + 8) + data
    out.write_bytes(b"icns" + struct.pack(">I", len(body) + 8) + body)


def write_svg(png, out):
    data = base64.b64encode(png.read_bytes()).decode("ascii")
    out.write_text(
        '<?xml version="1.0" encoding="UTF-8"?>\n'
        '<svg xmlns="http://www.w3.org/2000/svg" '
        'xmlns:xlink="http://www.w3.org/1999/xlink" '
        'width="512" height="512" viewBox="0 0 512 512">\n'
        f'  <image width="512" height="512" xlink:href="data:image/png;base64,{data}"/>\n'
        "</svg>\n"
    )


def main():
    # Desktop: window icon, launcher icon and the separate designer tool.
    targets = {
        "logo": ("qt/res/logo.png", "qt/res/windows/windows.ico", "qt/res/mac/mac.icns"),
        "designer": (
            "qt/res/designer.png",
            "qt/res/windows/designer.ico",
            "qt/res/mac/designer.icns",
        ),
    }
    for name, (png_name, ico_name, icns_name) in targets.items():
        png = ROOT / png_name
        square(LIGHT, 512, LIGHT_BG).save(png, format="PNG")
        write_ico(ROOT / ico_name, LIGHT, LIGHT_BG)
        write_icns(ROOT / icns_name, LIGHT, LIGHT_BG)
        write_svg(png, ROOT / f"qt/res/{name}-scalable.svg")

    # iOS: light, dark and tinted appearances, 1024x1024 and opaque.
    sets = {
        "iphone/Maps/Images.xcassets/Icon.appiconset": "",
        "iphone/Maps/Images.xcassets/Debug Icon.appiconset": "-Debug",
    }
    for folder, suffix in sets.items():
        out = ROOT / folder
        square(LIGHT, 1024, LIGHT_BG).save(out / f"Light{suffix}.png", format="PNG")
        square(DARK, 1024, DARK_BG).save(out / f"Dark{suffix}.png", format="PNG")
        grey = Image.open(LIGHT).convert("L").resize((1024, 1024), Image.LANCZOS)
        grey.convert("RGB").save(out / f"Tinted{suffix}.png", format="PNG")


if __name__ == "__main__":
    main()
