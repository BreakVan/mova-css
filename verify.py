"""Check the package before shipping a Windows build."""
from pathlib import Path
import re
exe = Path("MovaSource.exe").read_bytes()
assert exe.startswith(b"MZ")
assert b"PE\0\0\x64\x86" in exe[:512]
for name in ("gameui", "cstrike", "serverbrowser", "vgui", "platform"):
    raw = Path(f"resource/{name}_english.txt").read_bytes()
    assert raw.startswith(b"\xff\xfe") and exe.count(raw) == 1
    text = raw.decode("utf-16")
    lines = text.split("\r\n")
    assert lines[:5] == ['"lang"', '{', '\t"Language"\t"English"', '\t"Tokens"', '\t{']
    assert lines[-3:] == ['\t}', '}', '']
    keys = set()
    for line in lines[5:-3]:
        row = re.fullmatch(r'\t\t"([^"]+)"\t"([^"]*)"', line)
        assert row, line
        key = row[1].casefold()
        assert key not in keys, key
        keys.add(key)
    if name in ("vgui","platform"):
        continue
    assert {"vac_connectingtosecureserver","serverbrowser_favoritestab","serverbrowser_serverscountwithblacklist","serverbrowser_quicklistcheck","serverbrowser_addserver"} <= keys
    if name != "serverbrowser":
        assert {"gameui_gamemenu_findservers","gameui_crosshairltblue","gameui_downloading"} <= keys
    print(name, len(keys), "unique keys, verified in executable")

# Compare all embedded Windows icons with the corresponding ICO frames.
from struct import unpack_from
ico = Path("assets/MovaSource.ico").read_bytes()
count = unpack_from("<H", ico, 4)[0]
assert count == 9
for index in range(count):
    length, offset = unpack_from("<II", ico, 14 + index * 16)
    assert length and exe.count(ico[offset:offset+length]) == 1
print(count, "icon frames verified in EXE")

from zipfile import ZipFile
maps = list(Path("maps").glob("*.txt"))
assert len(maps)==18
for path in maps + [Path("resource/titles.txt")]:
    assert path.read_bytes() in exe, path
with ZipFile("dist/MovaSource.zip") as archive:
    assert archive.testzip() is None
    for path in ["MovaSource.exe","README.md","assets/mova.svg"]:
        assert archive.read("MovaSource/"+path)==Path(path).read_bytes()
print("18 maps, menus and archive verified")
