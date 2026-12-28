#!/usr/bin/env bash
set -eu
node test-lacinka.cjs
node bundle.cjs
gcc -O2 -ffunction-sections -fdata-sections -fshort-wchar -Wl,--gc-sections,-z,noexecstack test.c -o test
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
testbin=$PWD/test
cd "$tmp"
mkdir -p Steam/steamapps 'D:/Library/steamapps/common/Counter-Strike Source/'{cstrike,hl2,platform/servers}
touch 'D:/Library/steamapps/common/Counter-Strike Source/cstrike/gameinfo.txt'
echo '"libraryfolders" { "0" { "path" "Steam" } "1" { "path" "D:\\Library" } }' > Steam/steamapps/libraryfolders.vdf
echo '"AppState" { "appid" "240" "installdir" "Counter-Strike Source" }' > D:/Library/steamapps/appmanifest_240.acf
python3 - <<'PY'
import struct
from pathlib import Path
p=Path('D:/Library/steamapps/common/Counter-Strike Source/hl2')
for sub in ['platform/resource/vgui', 'platform/resource/platform', 'hl2/resource/chat']:
 target=p.parent/(sub+'_english.txt')
 target.parent.mkdir(exist_ok=True)
 target.write_bytes('"lang" { "Tokens" { "test" "example" } }'.encode("utf-16"))
for i,name in enumerate(['test','second']):
 t=('''"lang" { "Language" "English" "Tokens" { "my_connect" "Connect" "server_list" "Servers" "other" "Unchanged string" "tags_label" "Tags" } }''' if not i else '''"lang" { "Tokens" { "abc" "Footsteps" } }''').encode("utf-16")
 tree=b'txt\0servers\0'+(b'serverbrowser_english' if not i else b'valve_english')+b'\0'+struct.pack('<IHHIIH',0,6,32767 if not i else 1,0,len(t)-6,65535)+t[:6]+b'\0\0\0'
 (p/(name+'_dir.vpk')).write_bytes(struct.pack('<III',0x55aa1234,i+1,len(tree))+b'\0'*(16*i)+tree+(b'' if i else t[6:]))
 if i:(p/(name+'_001.vpk')).write_bytes(t[6:])
PY
"$testbin"
