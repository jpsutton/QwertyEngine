#!/usr/bin/env python3
"""Regenerate the platform icons from resources/qwertyengine.svg.

    scripts/make-icons.py

Writes resources/qwertyengine.ico (Windows) and resources/qwertyengine.icns
(macOS). Needs rsvg-convert and ImageMagick's magick. Run it after editing the
SVG and commit the results; the build does not regenerate them.
"""
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parent.parent
svg = root / "resources" / "qwertyengine.svg"


def render(size: int, out: Path) -> Path:
    subprocess.run(["rsvg-convert", "-w", str(size), "-h", str(size), "-o", str(out), str(svg)],
                   check=True)
    return out


def main() -> int:
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        pngs = {s: render(s, tmp / f"{s}.png") for s in (16, 24, 32, 48, 64, 128, 256, 512, 1024)}

        ico_sizes = (16, 24, 32, 48, 64, 128, 256)
        subprocess.run(["magick", *[str(pngs[s]) for s in ico_sizes],
                        str(root / "resources" / "qwertyengine.ico")], check=True)

        # ICNS: a header and one PNG-payload entry per size.
        types = {b"icp4": 16, b"icp5": 32, b"icp6": 64, b"ic07": 128,
                 b"ic08": 256, b"ic09": 512, b"ic10": 1024}
        body = b""
        for tag, size in types.items():
            data = pngs[size].read_bytes()
            body += tag + struct.pack(">I", len(data) + 8) + data
        icns = b"icns" + struct.pack(">I", len(body) + 8) + body
        (root / "resources" / "qwertyengine.icns").write_bytes(icns)
    return 0


if __name__ == "__main__":
    sys.exit(main())
