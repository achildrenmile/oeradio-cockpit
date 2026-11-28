#!/usr/bin/env python3
"""Convert the PPM files of the simulator to PNG. Usage: screenshots.py <in dir> <out dir>"""

import pathlib
import struct
import sys
import zlib


def chunk(kind: bytes, data: bytes) -> bytes:
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def convert(source: pathlib.Path, target: pathlib.Path) -> None:
    magic, size, depth, pixels = source.read_bytes().split(b"\n", 3)
    assert magic == b"P6" and depth == b"255"
    width, height = map(int, size.split())
    rows = b"".join(b"\0" + pixels[y * width * 3 : (y + 1) * width * 3] for y in range(height))
    header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    target.write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", header)
        + chunk(b"IDAT", zlib.compress(rows, 9))
        + chunk(b"IEND", b"")
    )


if __name__ == "__main__":
    source_dir, target_dir = map(pathlib.Path, sys.argv[1:3])
    target_dir.mkdir(parents=True, exist_ok=True)
    for ppm in sorted(source_dir.glob("*.ppm")):
        convert(ppm, target_dir / f"{ppm.stem}.png")
