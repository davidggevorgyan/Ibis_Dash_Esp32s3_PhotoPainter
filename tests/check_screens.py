#!/usr/bin/env python3
"""Compares the pictures of tools/preview.sh with the approved ones in tests/screens/.

tests/check_screens.py            fails when any pixel changed
tests/check_screens.py --approve  makes the current pictures the approved ones
"""
import shutil
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
RENDERED = ROOT / "build/preview"
APPROVED = ROOT / "tests/screens"


def pixels(path):
    """The size and the colour of every pixel of a PNG written by tools/preview/encode.py."""
    data, chunks, at = path.read_bytes(), {}, 8
    while at < len(data):
        size, = struct.unpack(">I", data[at:at + 4])
        chunks[data[at + 4:at + 8]] = data[at + 8:at + 8 + size]
        at += size + 12
    width, height = struct.unpack(">II", chunks[b"IHDR"][:8])
    palette = [chunks[b"PLTE"][i:i + 3] for i in range(0, len(chunks[b"PLTE"]), 3)]
    rows = zlib.decompress(chunks[b"IDAT"])
    return (width, height), [palette[i] for y in range(height) for i in rows[y * (width + 1) + 1:(y + 1) * (width + 1)]]


def difference(first, second):
    """What changed between two pictures, or None. The same pixels can be compressed differently."""
    if first.read_bytes() == second.read_bytes():
        return None
    (size, a), (other_size, b) = pixels(first), pixels(second)
    if size != other_size:
        return "size changed"
    count = sum(x != y for x, y in zip(a, b))
    return f"{count} pixel{'s' if count > 1 else ''} changed" if count else None


def pictures(folder):
    return {str(path.relative_to(folder)): path for path in folder.rglob("*.png")}


def compare(rendered, approved):
    new, old = pictures(rendered), pictures(approved)
    if not new:
        return ["no pictures, run tools/preview.sh"]
    problems = [f"{name}: not approved yet" for name in sorted(new.keys() - old.keys())]
    problems += [f"{name}: no longer drawn" for name in sorted(old.keys() - new.keys())]
    for name in sorted(new.keys() & old.keys()):
        change = difference(new[name], old[name])
        if change:
            problems.append(f"{name}: {change}")
    return problems


def approve(rendered, approved):
    new = pictures(rendered)
    if not new:
        sys.exit("no pictures, run tools/preview.sh")
    shutil.rmtree(approved, ignore_errors=True)
    for name, path in new.items():
        (approved / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy(path, approved / name)


if __name__ == "__main__":
    if sys.argv[1:] == ["--approve"]:
        approve(RENDERED, APPROVED)
        sys.exit()
    found = compare(RENDERED, APPROVED)
    if found:
        sys.exit("\n".join(found) + "\nLook at build/preview/. If the change is intended, run tests/check_screens.py --approve")
    print("screens match the approved pictures")
