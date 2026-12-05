source /etc/profile.d/devkit-env.sh

apt-get update && apt-get install p7zip-full python3 -y

# Install ctrulib
cd /build_dir
git clone https://github.com/smealum/ctrulib.git
cd ctrulib/libctru
make install release -j

# Install makerom and ctrtool
cd /build_dir
export ctr_ver=16
curl -LJO https://github.com/jakcron/Project_CTR/releases/download/v0."$ctr_ver"/makerom_0"$ctr_ver"_ctrtool.zip
7z e makerom_0"$ctr_ver"_ctrtool.zip -o/usr/bin Ubuntu/makerom
7z e makerom_0"$ctr_ver"_ctrtool.zip -o/usr/bin Ubuntu/ctrtool
chmod +x /usr/bin/makerom && chmod +x /usr/bin/ctrtool

#Build wumiibo
make clean && make -j2

#Create a folder for later use
mkdir -p 0004013000004002
mv 0004013000004002.cxi ./0004013000004002/0004013000004002.cxi

# Preserve exact module symbols for crash diagnosis, separate from install package.
mkdir -p /build_dir/debug-symbols
cp /build_dir/build_dir.elf /build_dir/debug-symbols/wumiibo.elf
find /build_dir/build -maxdepth 1 -name '*.map' -exec cp {} /build_dir/debug-symbols/ \;
"$DEVKITARM/bin/arm-none-eabi-nm" -n /build_dir/debug-symbols/wumiibo.elf > /build_dir/debug-symbols/wumiibo.nm.txt
"$DEVKITARM/bin/arm-none-eabi-objdump" -d /build_dir/debug-symbols/wumiibo.elf > /build_dir/debug-symbols/wumiibo.disassembly.txt
sha256sum /build_dir/0004013000004002/0004013000004002.cxi > /build_dir/debug-symbols/cxi.sha256
# Record suspected crash addresses from the first hardware report in CI logs.
"$DEVKITARM/bin/arm-none-eabi-addr2line" -f -C -e /build_dir/debug-symbols/wumiibo.elf 0x00105DB4 0x00105B78 0x00105B7C 0x00102874 0x00106BC0 0x0010BB38 || true
"$DEVKITARM/bin/arm-none-eabi-objdump" -d --start-address=0x00105B40 --stop-address=0x00105DE0 /build_dir/debug-symbols/wumiibo.elf || true


#Build helper
python3 scripts/generate_database.py
cp /etc/ssl/certs/ca-certificates.crt wumiibohelper/romfs/ca-bundle.crt
# Verify and map the already cached 0.8.9 CIA on the build host. The console
# never needs to download it again merely to migrate images.
curl -fsSL --retry 3 https://github.com/Propeex/wumiibo/releases/download/program-v137/wumiibohelper.cia -o /tmp/wumiibo-v137.cia
python3 scripts/prepare_image_catalog.py wumiibohelper/romfs/images /tmp/wumiibo-v137.cia wumiibohelper/romfs/images.tsv "$(git -c safe.directory=/build_dir rev-parse HEAD)"
rm /tmp/wumiibo-v137.cia
rm -rf wumiibohelper/romfs/images
cd wumiibohelper
make clean && make -j
mv wumiibohelper.3dsx ../0004013000004002/wumiibohelper.3dsx

# Exact helper symbols for HOME/launch freeze diagnosis.
cp /build_dir/wumiibohelper/wumiibohelper.elf /build_dir/debug-symbols/wumiibohelper.elf
find /build_dir/wumiibohelper/build -maxdepth 1 -name '*.map' -exec cp {} /build_dir/debug-symbols/ \;
"$DEVKITARM/bin/arm-none-eabi-nm" -n /build_dir/debug-symbols/wumiibohelper.elf > /build_dir/debug-symbols/wumiibohelper.nm.txt
sha256sum /build_dir/0004013000004002/wumiibohelper.3dsx > /build_dir/debug-symbols/helper.sha256

# Reuse these pinned binaries in the host packaging stage.
mkdir -p /build_dir/package-tools
cp /usr/bin/makerom /usr/bin/ctrtool /build_dir/package-tools/
