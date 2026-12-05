#!/usr/bin/env python3
import json, pathlib
root=pathlib.Path(__file__).resolve().parents[1]
def read(p): return json.loads((root/p).read_text(encoding="utf8"))
version=read("updates/database-version.json")["version"]
games=read("jsons/gameids.json")
amiibos=read("jsons/amiibos.json")
names={r["id"]:r["ko"] for r in read("localization/animal-crossing-review.json")}
titles=read("localization/korean-title-names.json")
assert set(games)==set(amiibos)
seen=set()
for k,ids in games.items():
    for tid in ids:
        n=int(tid,16);assert n>>32==0x00040000 and n not in seen,(k,tid)
        seen.add(n)
    rows=amiibos[k]
    assert len({int(i,16) for _,i in rows})==len(rows),k
assert all(int(i,16) in seen for i in titles)
known={i.lower() for rows in amiibos.values() for _,i in rows}
assert set(names)<=known
bundle=dict(schema=1,version=version,gameids=games,amiibos=amiibos,names=names,titles=titles)
data=json.dumps(bundle,ensure_ascii=False,separators=(",",":"))+"\n"
assert len(data.encode())<=2*1024*1024
(root/"wumiibohelper/romfs/database.json").write_text(data,encoding="utf8")
print(f"DB v{version}: {len(games)} groups, {len(seen)} titles, {len(names)}/{len(known)} Korean names, {len(titles)} Korean title overrides")
