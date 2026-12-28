#!/usr/bin/env python3
"""Writes firmware/timezones.h from this computer's time zone database."""
import pathlib
import re

ZONEINFO = pathlib.Path("/usr/share/zoneinfo")
AREAS = ["Africa", "America", "Antarctica", "Arctic", "Asia", "Atlantic", "Australia", "Europe", "Indian", "Pacific"]
OUTPUT = pathlib.Path(__file__).resolve().parent.parent / "firmware" / "timezones.h"


def rule(path):
    """The POSIX rule that ends a zone file, in a form the ESP32's C library reads."""
    data = path.read_bytes()
    if not data.startswith(b"TZif"):
        return None
    text = data.rstrip(b"\n").rsplit(b"\n", 1)[1].decode("ascii")
    # It does not read <+04> names, so those get letters; only the offsets matter here.
    names = iter(["STD", "DST"])
    text = re.sub(r"<[^>]*>", lambda _: next(names), text)
    # Nor a change before midnight (Greenland), which then happens an hour late.
    return re.sub(r"/-\d+", "/0", text)


def main():
    paths = [path for area in AREAS for path in (ZONEINFO / area).rglob("*") if path.is_file()]
    zones = {path.relative_to(ZONEINFO).as_posix(): rule(path) for path in paths}
    zones["UTC"] = "UTC0"
    version = (ZONEINFO / "+VERSION").read_text().strip()
    lines = [f'  {{"{name}", "{value}"}},' for name, value in sorted(zones.items()) if value]
    OUTPUT.write_text(
        f"""// Made by tools/make_timezones.py from tz database {version}; do not edit.
#pragma once

struct Timezone {{
  const char *name;
  const char *rule;
}};

static const Timezone TIMEZONES[] = {{
"""
        + "\n".join(lines)
        + "\n};\n"
    )
    print(f"{len(lines)} zones written to {OUTPUT}")


if __name__ == "__main__":
    main()
