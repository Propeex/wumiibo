#!/usr/bin/env bash
set -euo pipefail
test "$GITHUB_REPOSITORY" = Propeex/wumiibo
test "$(git rev-parse HEAD)" = "$EXPECTED_HEAD"
candidate=/tmp/wumiibo-test
base=$(mktemp -d)
trap 'rm -rf "$base"' EXIT
# Use the original beta 8 artifact, never rebuild its version number.
gh run download 47549979308 --repo "$GITHUB_REPOSITORY" --name wumiibo-korean-localization --dir "$base/base"
(cd "$base/base"; sha256sum -c SHA256SUMS.txt)
(cd "$candidate"; sha256sum -c SHA256SUMS.txt)
python3 - "$base/base" "$candidate" <<'PY'
import hashlib,json,pathlib,sys
for folder,version,dbv in [(sys.argv[1],128,1),(sys.argv[2],129,2)]:
    p=pathlib.Path(folder)
    for kind,expected in [('program',version),('database',dbv)]:
        m=json.loads((p/f'{kind}-manifest.json').read_text())
        assert m['schema']==1 and m['kind']==kind and m['version']==expected
        for name,spec in m['files'].items():
            data=(p/name).read_bytes()
            assert len(data)==spec['size'] and hashlib.sha256(data).hexdigest()==spec['sha256']
    assert not (p/'wumiiborecovery.cia').exists()
print('Exact base and candidate manifests verified')
PY
publish(){
  local tag="$1" target="$2" dir="$3"; shift 3
  local args=() asset
  for asset in "$@"; do args+=("$dir/$asset"); done
  if ! gh release view "$tag" --repo "$GITHUB_REPOSITORY" >/dev/null 2>&1; then
    gh release create "$tag" "${args[@]}" --repo "$GITHUB_REPOSITORY" --target "$target" --prerelease --title "Wumiibo-KR update test $tag" --notes "Hardware test only. Not a verified stable release. Preserve prior CIA/CXI backup."
  fi
  local verify="$base/verify-$tag"
  mkdir -p "$verify"
  for asset in "$@"; do
    gh release download "$tag" --repo "$GITHUB_REPOSITORY" --pattern "$asset" --dir "$verify"
    cmp "$dir/$asset" "$verify/$asset"
  done
}
publish program-v128 a1e7909578fa928916ef3af5e6e1675cae025d1d "$base/base" wumiibohelper.cia 0004013000004002.cxi wumiibohelper.3dsx program-manifest.json
publish program-v129 10f64afb90e422030037720c0b459bdab49b69ad "$candidate" wumiibohelper.cia 0004013000004002.cxi wumiibohelper.3dsx program-manifest.json
publish database-v2 10f64afb90e422030037720c0b459bdab49b69ad "$candidate" database.json database-manifest.json
# Switch both channels only after all downloaded release assets match.
git fetch origin korean-localization
test "$(git rev-parse origin/korean-localization)" = "$EXPECTED_HEAD"
cp "$candidate/program-manifest.json" updates/program.json
cp "$candidate/database-manifest.json" updates/database.json
git config user.name "github-actions[bot]"
git config user.email "41898282+github-actions[bot]@users.noreply.github.com"
git add updates/program.json updates/database.json
git commit -m "Activate explicitly requested update test channels [skip ci]"
git push origin HEAD:refs/heads/korean-localization
