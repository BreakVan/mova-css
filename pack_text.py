"""Build the public translation archive exclusively from approved translation resources."""
import argparse
import hashlib
import re
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parent
ZIP = ROOT / "dist/MovaSource-manual.zip"
CHECKSUM = ZIP.with_suffix(".zip.sha256")
PREFIX = "MovaSource/"
CUSTOM = PREFIX + "cstrike/custom/MovaSource"
MAPS = """cs_assault cs_compound cs_havana cs_italy cs_militia cs_office
de_aztec de_cbble de_chateau de_dust de_dust2 de_inferno de_nuke de_piranesi
de_port de_prodigy de_tides de_train""".split()


def read_text(path, encoding="utf-8"):
    file = ROOT / path
    if file.is_symlink() or ROOT not in file.resolve().parents:
        raise ValueError(path)
    text = file.read_bytes().decode(encoding).replace("\r\n", "\n")
    if not text.strip() or "\0" in text or text.startswith("MZ"):
        raise ValueError(path)
    return text


def dictionary(name):
    text = read_text(f"resource/{name}_english.txt", "utf-16-le")
    header = '\ufeff"lang"\n{\n\t"Language"\t"English"\n\t"Tokens"\n\t{\n'
    end = '\t}\n}\n'
    if not text.startswith(header) or not text.endswith(end):
        raise ValueError(name)
    rows = {}
    for line in text[len(header):-len(end)].split("\n")[:-1]:
        match = re.fullmatch(r'\t\t"([^"]+)"\t"([^"]*)"', line)
        if not match or match[1].casefold() in rows:
            raise ValueError(f"{name}: malformed or duplicate token")
        rows[match[1].casefold()] = line
    if name == "serverbrowser" and (len(rows) < 213 or "serverbrowser_addserver" not in rows):
        raise ValueError("Missing server browser strings")
    return text.replace("\n", "\r\n").encode("utf-16-le"), rows, header, end


STARTUP = f"{CUSTOM}/materials/console/startup_loading.vtf"
STARTUP_SHA256 = "9a565ebb490ed9723a3ed3dc1a43261c212b517e9f0993f025cf534f69a105dd"


def manual_guide():
    """Exclude the app download block from the standalone manual archive."""
    guide = read_text("README.md").split("\n", 2)[2]
    intro, start, rest = guide.partition("<!-- app-only -->\n")
    _, end, manual = rest.partition("<!-- /app-only -->\n")
    if not start or not end or not manual.strip():
        raise ValueError("Missing manual download section in README.md")
    return (intro + manual).replace("\n", "\r\n").encode("utf-8-sig")


def resources():
    texture = ROOT / "assets/startup_loading.vtf"
    if texture.is_symlink() or ROOT not in texture.resolve().parents:
        raise ValueError(texture)
    data = texture.read_bytes()
    if hashlib.sha256(data).hexdigest() != STARTUP_SHA256:
        raise ValueError("Unexpected startup texture")
    files = {STARTUP: data}
    for name in ("cstrike", "gameui", "serverbrowser", "vgui", "platform"):
        data, rows, header, end = dictionary(name)
        filename = name + "_english.txt"
        if name in ("cstrike", "gameui"):
            files[f"{CUSTOM}/resource/{filename}"] = data
        elif name == "serverbrowser":
            files[f"{CUSTOM}/servers/{filename}"] = data
            files[f"{PREFIX}platform/servers/{filename}"] = data
        else:
            files[f"{PREFIX}platform/resource/{filename}"] = data
        if name == "cstrike":
            keys = ("chat_filterbutton", "filter_joinleave", "filter_namechange",
                    "filter_publicchat", "filter_servermsg", "filter_teamchange",
                    "filter_achievement", "chat_say", "chat_say_team", "chat_say_party")
            chat = header + "".join(rows[key] + "\n" for key in keys) + end
            files[PREFIX + "hl2/resource/chat_english.txt"] = chat.replace("\n", "\r\n").encode("utf-16-le")
    for name in MAPS:
        files[f"{CUSTOM}/maps/{name}.txt"] = read_text(f"maps/{name}.txt").replace("\n", "\r\n").encode()
    files[f"{CUSTOM}/scripts/titles.txt"] = read_text("resource/titles.txt").replace("\n", "\r\n").encode()
    files[PREFIX + "README.txt"] = manual_guide()
    return files


def verify(path, expected):
    with ZipFile(path) as archive:
        if sorted(archive.namelist()) != sorted(expected) or archive.testzip() is not None:
            raise ValueError("Unexpected archive entries or CRC failure")
        for entry in archive.infolist():
            name = entry.filename
            if ((name != STARTUP and not name.endswith(".txt")) or entry.flag_bits & 1 or
                    entry.external_attr >> 16 != 0o100644 or archive.read(name) != expected[name]):
                raise ValueError(name)
    return hashlib.sha256(path.read_bytes()).hexdigest() + "  " + ZIP.name + "\n"


def main(check):
    files = resources()
    if not check:
        ZIP.parent.mkdir(exist_ok=True)
        tmp = ZIP.with_suffix(".tmp")
        with ZipFile(tmp, "w") as archive:
            for name in sorted(files):
                info = ZipInfo(name)
                info.create_system = 3
                info.external_attr = 0o100644 << 16
                archive.writestr(info, files[name], compress_type=ZIP_DEFLATED)
        digest = verify(tmp, files)
        tmp.replace(ZIP)
        CHECKSUM.write_bytes(digest.encode("ascii"))
    if verify(ZIP, files) != CHECKSUM.read_text("ascii"):
        raise ValueError("Archive checksum mismatch")
    print(f"Verified {len(files)-1} text files and one startup texture. No installers or executable entries.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    main(parser.parse_args().check)
