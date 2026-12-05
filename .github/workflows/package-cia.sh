#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
root="$PWD"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/banner" "$tmp/romfs"
curl -fL --retry 3 https://github.com/carstene1ns/3ds-bannertool/releases/download/1.2.3/bannertool-1.2.3-linux.tar.gz -o "$tmp/banner.tar.gz"
tar -xzf "$tmp/banner.tar.gz" -C "$tmp/banner"
banner="$(find "$tmp/banner" -type f -name bannertool -print -quit)"
chmod +x "$banner"
curl -fL --retry 3 https://github.com/dnasdw/3dstool/releases/download/v1.2.6/3dstool_linux_x86_64.tar.gz -o "$tmp/romfs.tar.gz"
tar -xzf "$tmp/romfs.tar.gz" -C "$tmp/romfs"
romfs="$(find "$tmp/romfs" -type f -name 3dstool -print -quit)"
chmod +x "$romfs"
cd "$root/wumiibohelper"
"$banner" makebanner -i cia/banner.png -ca cia/audio.cwav -o "$tmp/banner.bnr"
"$romfs" -ctf romfs "$tmp/romfs.bin" --romfs-dir romfs
"$root/package-tools/makerom" -f cia -o wumiibohelper.cia -target t -major 0 -minor 7 -micro 0 -elf wumiibohelper.elf -icon wumiibohelper.smdh -banner "$tmp/banner.bnr" -rsf cia/wumiibohelper.rsf -romfs "$tmp/romfs.bin"
test -s wumiibohelper.cia
"$banner" makesmdh -i gfx/icon_app.png -s "Wumiibo-KR Recovery" -l "Safe program updater and recovery" -p "Wumiibo-KR" -o "$tmp/recovery.smdh"
sed -e 's/0xDF11/0xDF12/' -e 's/CTR-N-WUMI/CTR-N-WUMR/' cia/wumiibohelper.rsf > "$tmp/recovery.rsf"
"$root/package-tools/makerom" -f cia -o wumiiborecovery.cia -target t -major 0 -minor 7 -micro 0 -elf wumiibohelper.elf -icon "$tmp/recovery.smdh" -banner "$tmp/banner.bnr" -rsf "$tmp/recovery.rsf" -romfs "$tmp/romfs.bin"
test -s wumiiborecovery.cia
"$root/package-tools/ctrtool" -i wumiiborecovery.cia > "$root/debug-symbols/recovery-cia-info.txt"
mv wumiiborecovery.cia "$root/0004013000004002/"
cp romfs/database.json "$root/0004013000004002/database.json"
"$root/package-tools/ctrtool" -i wumiibohelper.cia > "$root/debug-symbols/helper-cia-info.txt"
mv wumiibohelper.cia "$root/0004013000004002/"
cd "$root/0004013000004002"
python3 "$root/scripts/generate_release_manifests.py" "$PWD" 112
sha256sum 0004013000004002.cxi wumiibohelper.3dsx wumiibohelper.cia wumiiborecovery.cia database.json program-manifest.json database-manifest.json > SHA256SUMS.txt
