#!/usr/bin/env python3
"""Do not silently change the independent image resource set on a code release."""
import hashlib,pathlib,sys
root=pathlib.Path(sys.argv[1]); catalog=pathlib.Path(sys.argv[2]).read_bytes()
assert hashlib.sha256(catalog).hexdigest()=="273458f9e65bf09c5e8c71b07c72d0695d74326528e178776d87dac809526254"
lines=catalog.decode("ascii").splitlines()
assert lines[0]=="WKRIMG1 cbbdecf2a7676e71b26853d33a557c9aa31c6b49"
expected={}
for line in lines[1:]:
    name,size,digest,offset=line.split()
    assert name not in expected
    expected[name]=(int(size),digest)
actual={p.name:(p.stat().st_size,hashlib.sha256(p.read_bytes()).hexdigest()) for p in root.glob("*.t3x")}
assert actual==expected
print("Unchanged image catalogue:",len(actual),"images")
