#!/usr/bin/env bash
set -euo pipefail
test "$GITHUB_REPOSITORY" = Propeex/wumiibo
test "$(git rev-parse HEAD)" = "$EXPECTED_HEAD"
test -n "$GH_TOKEN"
base_run=47555937531
base_sha=8ff36422d0c8f4de48aac7c34f80c1d66da38909
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Only use exact successful build runs; never rebuild a published version.
gh run watch "$base_run" --repo "$GITHUB_REPOSITORY" --exit-status --interval 10
test "$(gh run view "$base_run" --repo "$GITHUB_REPOSITORY" --json headSha,conclusion --jq 'select(.conclusion=="success") | .headSha')" = "$base_sha"
candidate_run=""
for ((i=0;i<60;i++)); do
  candidate_run=$(gh run list --repo "$GITHUB_REPOSITORY" --workflow main.yml --commit "$EXPECTED_HEAD" --event push --limit 1 --json databaseId --jq '.[0].databaseId // empty')
  if [[ -n "$candidate_run" ]]; then break; fi
  sleep 5
done
test -n "$candidate_run"
gh run watch "$candidate_run" --repo "$GITHUB_REPOSITORY" --exit-status --interval 10
test "$(gh run view "$candidate_run" --repo "$GITHUB_REPOSITORY" --json headSha,conclusion --jq 'select(.conclusion=="success") | .headSha')" = "$EXPECTED_HEAD"
gh run download "$base_run" --repo "$GITHUB_REPOSITORY" --name wumiibo-korean-localization --dir "$tmp/136"
gh run download "$candidate_run" --repo "$GITHUB_REPOSITORY" --name wumiibo-korean-localization --dir "$tmp/137"
for v in 136 137; do (cd "$tmp/$v"; sha256sum -c SHA256SUMS.txt); done
python3 - "$tmp" <<'PY'
import hashlib,json,pathlib,sys
p=pathlib.Path(sys.argv[1])
for v in (136,137):
    root=p/str(v)
    m=json.loads((root/'program-manifest.json').read_text())
    assert m['schema']==1 and m['kind']=='program' and m['version']==v
    assert m['min_recovery']==(130 if v==136 else 136)
    assert set(m['files'])=={'wumiibohelper.cia','0004013000004002.cxi','wumiibohelper.3dsx'}
    for name,spec in m['files'].items():
        data=(root/name).read_bytes()
        assert len(data)==spec['size'] and hashlib.sha256(data).hexdigest()==spec['sha256']
    assert json.loads((root/'database.json').read_text())['version']==3
    assert not (root/'wumiiborecovery.cia').exists()
PY
publish(){
  local v="$1" sha="$2" tag="program-v$1" dir="$tmp/$1"
  local files=(wumiibohelper.cia 0004013000004002.cxi wumiibohelper.3dsx program-manifest.json)
  local args=() asset
  for asset in "${files[@]}"; do args+=("$dir/$asset"); done
  if ! gh release view "$tag" --repo "$GITHUB_REPOSITORY" >/dev/null 2>&1; then
    gh release create "$tag" "${args[@]}" --repo "$GITHUB_REPOSITORY" --target "$sha" --prerelease --title "Wumiibo-KR 0.8.$((v-128)) beta" --notes "Hardware test only. v136 is the manual baseline; v137 is the internet update target. Preserve SD backup; CIA installation source may be deleted."
  fi
  # Fetch public bytes without credentials, including the manifests.
  for asset in "${files[@]}"; do
    curl -fsSL --retry 3 "https://github.com/$GITHUB_REPOSITORY/releases/download/$tag/$asset" -o "$tmp/verify"
    cmp "$dir/$asset" "$tmp/verify"
  done
}
publish 136 "$base_sha"
publish 137 "$EXPECTED_HEAD"
git fetch origin korean-localization
test "$(git rev-parse origin/korean-localization)" = "$EXPECTED_HEAD"
# DB already passed real-device update; do not touch that channel.
cp "$tmp/137/program-manifest.json" updates/program.json
git config user.name "github-actions[bot]"
git config user.email "41898282+github-actions[bot]@users.noreply.github.com"
git add updates/program.json
git commit -m "Activate resumable v136 to v137 hardware-test channel [skip ci]"
git push origin HEAD:refs/heads/korean-localization
