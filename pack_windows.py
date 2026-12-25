"""Package the verified Windows build separately from the manual translation."""
from pathlib import Path
import hashlib
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

def package():
    exe = Path("MovaSource.exe").read_bytes()
    if not exe.startswith(b"MZ") or b"PE\0\0\x64\x86" not in exe[:512]:
        raise ValueError("Expected Windows x64 executable")
    guide = Path("README.md").read_text("utf8").split("## Ручная версія без праграмы", 1)[0].split("\n", 2)[2]
    items = {"MovaSource/MovaSource.exe": exe,
             "MovaSource/README.txt": guide.replace("\n", "\r\n").encode("utf-8-sig")}
    target = Path("dist/MovaSource.zip")
    target.parent.mkdir(exist_ok=True)
    with ZipFile(target, "w") as archive:
        for name, data in items.items():
            info = ZipInfo(name)
            info.create_system = 3
            info.external_attr = 0o100644 << 16
            archive.writestr(info, data, compress_type=ZIP_DEFLATED)
    with ZipFile(target) as archive:
        if archive.namelist() != list(items) or any(archive.read(k) != v for k, v in items.items()):
            raise ValueError("Invalid Windows archive")
    digest = hashlib.sha256(target.read_bytes()).hexdigest()
    target.with_suffix(".zip.sha256").write_bytes((digest + "  " + target.name + "\n").encode("ascii"))

if __name__ == "__main__":
    package()
