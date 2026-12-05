#!/usr/bin/env python3
"""Build a small catalogue of images, with verified offsets into the exact v137 CIA."""
import hashlib,pathlib,re,sys
source=pathlib.Path(sys.argv[1])
old=pathlib.Path(sys.argv[2]).read_bytes()
out=pathlib.Path(sys.argv[3])
ref=sys.argv[4]
assert re.fullmatch(r"[0-9a-f]{40}",ref)
assert hashlib.sha256(old).hexdigest()=="ddb728204e3f202cc4d03ac0d1691888be149fef8e60ff98efe8982122970599"
rows=[]
for image in sorted(source.glob("*.t3x")):
    assert re.fullmatch(r"[0-9a-f]{16}\.t3x",image.name)
    b=image.read_bytes()
    assert 0<len(b)<=1024*1024
    offset=old.find(b)
    assert offset>0, f"Cannot migrate existing image: {image.name}"
    assert old[offset:offset+len(b)]==b
    rows.append((offset,image.name,len(b),hashlib.sha256(b).hexdigest()))
assert len(rows)==827
out.write_text("WKRIMG1 "+ref+"\n"+"".join(f"{name} {size} {digest} {offset}\n" for offset,name,size,digest in sorted(rows)),encoding="ascii")
print(f"Image migration verified: {len(rows)} images, {sum(r[2] for r in rows)} bytes; catalogue {out.stat().st_size} bytes")
