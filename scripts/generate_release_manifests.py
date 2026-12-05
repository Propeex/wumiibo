#!/usr/bin/env python3
"""Generate release candidates; never publish channels automatically."""
import json,hashlib,pathlib,sys
root=pathlib.Path(sys.argv[1]);v=int(sys.argv[2])
def spec(name):
    data=(root/name).read_bytes()
    return {"size":len(data),"sha256":hashlib.sha256(data).hexdigest()}
def write(name,obj):
    (root/name).write_text(json.dumps(obj,indent=2)+"\n",encoding="utf8")
write("program-manifest.json",{"schema":1,"kind":"program","version":v,"min_recovery":146 if v>=147 else 144 if v>=145 else 137 if v>=144 else 136 if v>=137 else 130,"files":{n:spec(n) for n in ["wumiibohelper.cia","0004013000004002.cxi","wumiibohelper.3dsx"]}})
db=json.loads((root/"database.json").read_text(encoding="utf8"))
write("database-manifest.json",{"schema":1,"kind":"database","version":db["version"],"min_app":147 if db["version"]>=4 else 112,"files":{"database.json":spec("database.json")}})
