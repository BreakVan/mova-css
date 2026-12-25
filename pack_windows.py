"""Create a Windows release only after verification. Never run the installer."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED


def scan(path):
    scanner = Path(os.environ["ProgramFiles"]) / "Windows Defender/MpCmdRun.exe"
    result = subprocess.run([str(scanner), "-Scan", "-ScanType", "3", "-File", str(path.resolve())],
                            check=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
    # Exit code 0 also covers remediation. Require an explicit clean verdict.
    if b"found no threats." not in result.stdout.lower():
        raise RuntimeError("No explicit clean Defender verdict. Release stopped.")


def verify_signed(path):
    if sys.platform != "win32":
        raise RuntimeError("Windows and the Windows SDK are required")
    subprocess.run(["signtool.exe", "verify", "/pa", "/all", "/v", str(path.resolve())],
                   check=True, timeout=120)


def package():
    source = Path("MovaSource.exe")
    target = Path("dist/MovaSource.zip")
    exe = source.read_bytes()
    if hashlib.sha256(exe).hexdigest() == "3dc45ac9d8d0e3f1371b665c105661728bd13295d7192a77dd2f8eb8594fb1d3":
        raise RuntimeError("Withdrawn build. Release stopped.")
    verify_signed(source)
    scan(source)
    subprocess.run([sys.executable, "-E", "verify.py"], check=True)
    subprocess.run([sys.executable, "-E", "-m", "unittest", "test_pack", "test_release"], check=True)
    if source.read_bytes() != exe:
        raise RuntimeError("Executable changed during validation")
    guide = ("Mova Source — Counter-Strike: Source па-беларуску\r\n\r\n"
             "Закрыйце гульню. У Steam выберыце англійскую мову гульні.\r\n"
             "Распакуйце праграму па-за гульнёй. Праверце шлях да гульні.\r\n"
             "Не змешвайце ручную ўстаноўку з устаноўкай праз праграму.\r\n")
    items = {"MovaSource/MovaSource.exe": exe,
             "MovaSource/README.txt": guide.encode("utf-8-sig")}
    target.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as tmp:
        staged = Path(tmp) / target.name
        with ZipFile(staged, "w") as archive:
            for name, data in items.items():
                info = ZipInfo(name)
                info.create_system = 3
                info.external_attr = 0o100644 << 16
                archive.writestr(info, data, compress_type=ZIP_DEFLATED)
        digest = hashlib.sha256(staged.read_bytes()).hexdigest()
        scan(staged)
        with ZipFile(staged) as archive:
            if archive.namelist() != list(items) or any(archive.read(k) != v for k, v in items.items()):
                raise ValueError("Invalid Windows archive")
        if hashlib.sha256(staged.read_bytes()).hexdigest() != digest:
            raise RuntimeError("Archive changed during validation")
        checksum = staged.with_suffix(".zip.sha256")
        checksum.write_bytes((digest + "  " + target.name + "\n").encode("ascii"))
        staged.replace(target)
        checksum.replace(target.with_suffix(".zip.sha256"))


if __name__ == "__main__":
    package()
