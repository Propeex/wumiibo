"""Validate Korean name coverage without a 3DS SDK."""
import json
import pathlib
import re

root = pathlib.Path(__file__).resolve().parents[1]
def read(path):
    return json.loads((root / path).read_text(encoding="utf-8"))
source = read("jsons/amiibos.json")
assert source == read("wumiibohelper/romfs/amiibos.json")
known = {i.lower() for rows in source.values() for _, i in rows}
assert all(re.fullmatch(r"0x[0-9a-f]{16}", i) for i in known)
mapped_rows = read("localization/animal-crossing-review.json")
pending_rows = read("localization/untranslated-amiibos.json")
mapped = {r["id"]: r["ko"] for r in mapped_rows}
pending = {r["id"] for r in pending_rows}
assert len(mapped) == len(mapped_rows) and len(pending) == len(pending_rows)
assert not mapped.keys() & pending
assert mapped.keys() | pending == known
assert mapped["0x0214000100e40502"] == "병태"
header = (root / "wumiibohelper/source/KoreanNames.hpp").read_text(encoding="utf-8")
assert dict(re.findall(r'\{"(0x[0-9a-f]{16})", "([^"]+)"\}', header)) == mapped
nl = source["animal-crossing-new-leaf"]
print(f"All IDs: {len(mapped)}/{len(known)} localized; New Leaf: {sum(i.lower() in mapped for _, i in nl)}/{len(nl)}")
