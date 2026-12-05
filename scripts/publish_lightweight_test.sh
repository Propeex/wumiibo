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
assert m['version']==144 and m['min_recovery']==137 and m['schema']==1 and m['kind']=='program'
assert set(m['files'])=={'wumiibohelper.cia','0004013000004002.cxi','wumiibohelper.3dsx'}
for name,s in m['files'].items():
    b=(p/name).read_bytes()
    assert len(b)==s['size'] and hashlib.sha256(b).hexdigest()==s['sha256']
assert m['files']['wumiibohelper.cia']['size']<3000000
assert m['files']['wumiibohelper.3dsx']['size']<3000000
assert json.loads((p/'database.json').read_text())['version']==3
catalog=(p/'images.tsv').read_bytes()
lines=catalog.decode('ascii').splitlines()
assert lines[0]=='WKRIMG1 '+sys.argv[3]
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
    gh release create "$tag" "${args[@]}" --repo "$GITHUB_REPOSITORY" --target "$target" --prerelease --title "$title" --notes "Hardware-test beta. Upgrade from verified 0.8.9 using its existing cached CIA for offline image migration. Preserve the previous package and SD backup. Real-device image migration and rollback not yet verified."
  fi
  for name in "$@"; do
    curl -fsSL --retry 3 "https://github.com/$GITHUB_REPOSITORY/releases/download/$tag/$name" -o "$tmp/verify"
    cmp "$tmp/build/$name" "$tmp/verify"
  done
}
publish images-v1 'Wumiibo-KR image catalogue v1' images.tsv
publish program-v144 'Wumiibo-KR 0.9.0 beta' wumiibohelper.cia 0004013000004002.cxi wumiibohelper.3dsx program-manifest.json
git fetch origin korean-localization
test "$(git rev-parse origin/korean-localization)" = "$EXPECTED_HEAD"
cp "$tmp/build/program-manifest.json" updates/program.json
cp "$tmp/images.json" updates/images.json
git config user.name "github-actions[bot]"
git config user.email "41898282+github-actions[bot]@users.noreply.github.com"
git add updates/program.json updates/images.json
git commit -m "Activate verified lightweight v144 and image catalogue v1 [skip ci]"
git push origin HEAD:refs/heads/korean-localization
