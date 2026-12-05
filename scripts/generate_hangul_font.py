#!/usr/bin/env python3
"""Generate a 16x16 Hangul bitmap table from GNU Unifont, at build time."""
import gzip
import pathlib
import urllib.request
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
VERSION = "16.0.04"
URL = f"https://unifoundry.com/pub/unifont/unifont-{VERSION}/font-builds/unifont-{VERSION}.hex.gz"
TARGET = ROOT / "source" / "hangul_font.generated.h"
if TARGET.exists() and len(sys.argv) == 1:
    raise SystemExit(0)
if len(sys.argv) > 1:
    raw = pathlib.Path(sys.argv[1]).read_bytes()
else:
    import time
    for attempt in range(3):
        try:
            with urllib.request.urlopen(URL, timeout=35) as response:
                raw = response.read()
            break
        except (OSError, urllib.error.URLError):
            if attempt == 2:
                raise
            time.sleep(2 ** attempt)
if raw[:2] == b"\x1f\x8b":
    raw = gzip.decompress(raw)
glyphs = {}
for line in raw.decode("ascii").splitlines():
    if ":" not in line:
        continue
    key, value = line.split(":", 1)
    cp = int(key, 16)
    if (0xAC00 <= cp <= 0xD7A3) or (0x3131 <= cp <= 0x318E):
        if len(value) == 64:
            glyphs[cp] = [int(value[i:i+4], 16) for i in range(0, 64, 4)]
        elif len(value) == 32:
            glyphs[cp] = [int(value[i:i+2], 16) << 4 for i in range(0, 32, 2)]
        else:
            raise ValueError(f"Unexpected glyph width: {cp:X}")
missing = [cp for cp in range(0xAC00, 0xD7A4) if cp not in glyphs]
if missing:
    raise ValueError(f"Missing {len(missing)} Hangul syllables")
with TARGET.with_suffix(".tmp").open("w", encoding="ascii") as out:
    out.write("/* Generated from GNU Unifont 16.0.04; see localization/FONT.md. GPL-2.0-or-later. */\n#pragma once\n#include <stdint.h>\n")
    for label, start, end in [("hangul_syllables", 0xAC00, 0xD7A4), ("hangul_jamo", 0x3131, 0x318F)]:
        out.write(f"static const uint16_t {label}[{end-start}][16] = {{\n")
        for cp in range(start, end):
            out.write("    {" + ",".join(f"0x{x:04x}" for x in glyphs.get(cp, [0]*16)) + "},\n")
        out.write("};\n")
TARGET.with_suffix(".tmp").replace(TARGET)
