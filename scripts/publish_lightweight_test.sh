#!/usr/bin/env bash
set -euo pipefail
test "$GITHUB_REPOSITORY" = Propeex/wumiibo
test "$(git rev-parse HEAD)" = "$EXPECTED_HEAD"
test -n "$GH_TOKEN"
target="$EXPECTED_HEAD"
run=""
for ((i=0;i<60;++i)); do
  run=$(gh run list --repo "$GITHUB_REPOSITORY" --workflow main.yml --commit "$target" --event push --limit 1 --json databaseId --jq '.[0].databaseId // empty')
  [[ -z "$run" ]] || break
  sleep 5
done
test -n "$run"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
gh run watch "$run" --repo "$GITHUB_REPOSITORY" --exit-status --interval 10
test "$(gh run view "$run" --repo "$GITHUB_REPOSITORY" --json headSha,conclusion --jq 'select(.conclusion=="success") | .headSha')" = "$target"
gh run download "$run" --repo "$GITHUB_REPOSITORY" --name wumiibo-korean-localization --dir "$tmp/build"
(cd "$tmp/build"; sha256sum -c SHA256SUMS.txt)
python3 - "$tmp/build" "$tmp/images.json" "$target" <<'PY'
import hashlib,json,pathlib,re,sys
p=pathlib.Path(sys.argv[1])
m=json.loads((p/'program-manifest.json').read_text())
assert m['version']==147 and m['min_recovery']==146 and m['schema']==1 and m['kind']=='program'
assert set(m['files'])=={'wumiibohelper.cia','0004013000004002.cxi','wumiibohelper.3dsx'}
for name,s in m['files'].items():
    b=(p/name).read_bytes()
    assert len(b)==s['size'] and hashlib.sha256(b).hexdigest()==s['sha256']
assert json.loads((p/'database.json').read_text())['version']==4
d=json.loads((p/'database-manifest.json').read_text())
assert d['version']==4 and d['min_app']==147 and d['kind']=='database' and d['schema']==1
b=(p/'database.json').read_bytes()
assert d['files']['database.json']==dict(size=len(b),sha256=hashlib.sha256(b).hexdigest())
catalog=(p/'images.tsv').read_bytes()
lines=catalog.decode('ascii').splitlines()
assert hashlib.sha256(catalog).hexdigest()=='273458f9e65bf09c5e8c71b07c72d0695d74326528e178776d87dac809526254'
assert lines[0]=='WKRIMG1 cbbdecf2a7676e71b26853d33a557c9aa31c6b49'
assert len(lines)==828
seen=set()
for line in lines[1:]:
    name,size,h,offset=line.split()
    assert re.fullmatch(r'[0-9a-f]{16}\.t3x',name) and name not in seen
    seen.add(name)
    assert re.fullmatch(r'[0-9a-f]{64}',h)
    assert 0<int(offset)<28967872 and 0<int(size)<=1024*1024 and int(offset)+int(size)<=28967872
pathlib.Path(sys.argv[2]).write_text(json.dumps(dict(schema=1,version=1,size=len(catalog),sha256=hashlib.sha256(catalog).hexdigest()),indent=2)+'\n')
print('CIA bytes:',m['files']['wumiibohelper.cia']['size'],'catalogue bytes:',len(catalog))
PY
publish(){
  local tag="$1" title="$2"; shift 2
  local args=() name
  for name in "$@"; do args+=("$tmp/build/$name"); done
  if ! gh release view "$tag" --repo "$GITHUB_REPOSITORY" >/dev/null 2>&1; then
    gh release create "$tag" "${args[@]}" --repo "$GITHUB_REPOSITORY" --target "$target" --prerelease --title "$title" --notes "Korean data review and fixed consonant index. Batched directory reads. No automatic image maintenance. Hardware testing still required. CIA and CXI must be installed together."
  fi
  for name in "$@"; do
    curl -fsSL --retry 3 "https://github.com/$GITHUB_REPOSITORY/releases/download/$tag/$name" -o "$tmp/verify"
    cmp "$tmp/build/$name" "$tmp/verify"
  done
}
# Image catalogue is identical to v1; do not republish or activate a new image channel.
curl -fsSL --retry 3 "https://github.com/$GITHUB_REPOSITORY/releases/download/images-v1/images.tsv" -o "$tmp/verify"
cmp "$tmp/build/images.tsv" "$tmp/verify"
publish program-v147 'Wumiibo-KR 0.9.3 beta' wumiibohelper.cia 0004013000004002.cxi wumiibohelper.3dsx program-manifest.json
publish database-v4 'Wumiibo-KR database 4' database.json database-manifest.json
git fetch origin korean-localization
test "$(git rev-parse origin/korean-localization)" = "$EXPECTED_HEAD"
cp "$tmp/build/program-manifest.json" updates/program.json
cp "$tmp/build/database-manifest.json" updates/database.json
cmp "$tmp/images.json" updates/images.json
git config user.name "github-actions[bot]"
git config user.email "41898282+github-actions[bot]@users.noreply.github.com"
git add updates/program.json updates/database.json
git commit -m "Activate verified candidate v147 and DB4; retain image v1 [skip ci]"
git push origin HEAD:refs/heads/korean-localization
