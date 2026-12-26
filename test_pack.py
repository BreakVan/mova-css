"""Regression tests for the public archive. Never run the Windows installer."""
import shutil
import tempfile
import unittest
from pathlib import Path
from zipfile import ZipFile

import pack_text as pack


class TranslationPackage(unittest.TestCase):
    def test_release(self):
        pack.main(check=True)
        with ZipFile(pack.ZIP) as archive:
            names = archive.namelist()
            self.assertEqual(len(names), 28)
            self.assertEqual(sum("/maps/" in name for name in names), 18)
            browser = archive.read("MovaSource/platform/servers/serverbrowser_english.txt")
            self.assertEqual(browser, archive.read(pack.CUSTOM + "/servers/serverbrowser_english.txt"))
            text = browser.decode("utf-16")
            for label in ("Інтэрнэт", "Абранае", "Дадаць сервер"):
                self.assertIn(label, text)
            self.assertIn("Камандзе", archive.read("MovaSource/hl2/resource/chat_english.txt").decode("utf-16"))
            self.assertIn("Усталяванне ўручную", archive.read("MovaSource/README.txt").decode("utf-8-sig"))

    def test_manual_guide_excludes_app_download(self):
        guide = pack.manual_guide().decode("utf-8-sig")
        self.assertIn("MovaSource-manual.zip", guide)
        self.assertNotIn("MovaSource.exe", guide)
        self.assertNotIn("app-only", guide)

    def test_single_folder(self):
        with tempfile.TemporaryDirectory() as folder, ZipFile(pack.ZIP) as archive:
            root = Path(folder)
            archive.extractall(root)
            self.assertEqual(list(root.iterdir()), [root / "MovaSource"])
            self.assertEqual({p.name for p in (root / "MovaSource").iterdir()},
                             {"README.txt", "cstrike", "platform", "hl2"})

    def test_startup(self):
        import struct
        with ZipFile(pack.ZIP) as archive:
            self.assertEqual([n for n in archive.namelist() if not n.endswith(".txt")], [pack.STARTUP])
            data = archive.read(pack.STARTUP)
            self.assertEqual(struct.unpack_from("<4sIIIHH", data), (b"VTF\0", 7, 1, 64, 128, 64))
            self.assertEqual(struct.unpack_from("<IB", data, 52), (12, 1))
            self.assertEqual(len(data), 64 + 128 * 64 * 4)
            self.assertIn(255, data[67::4])
            self.assertIn(0, data[67::4])

    def test_unexpected_content(self):
        expected = pack.resources()
        with tempfile.TemporaryDirectory() as folder:
            target = Path(folder) / "test.zip"
            for extra in ("setup.exe", "../readme.txt", "unknown.txt", "unknown.vtf"):
                with self.subTest(extra=extra):
                    shutil.copyfile(pack.ZIP, target)
                    with ZipFile(target, "a") as archive:
                        archive.writestr(extra, b"")
                    with self.assertRaises(ValueError):
                        pack.verify(target, expected)

    def test_replaced_entry(self):
        expected = pack.resources()
        with tempfile.TemporaryDirectory() as folder:
            target = Path(folder) / "changed.zip"
            with ZipFile(pack.ZIP) as source, ZipFile(target, "w") as archive:
                for entry in source.infolist():
                    data = source.read(entry)
                    archive.writestr(entry, b"changed" if entry.filename == "MovaSource/README.txt" else data)
            with self.assertRaises(ValueError):
                pack.verify(target, expected)


if __name__ == "__main__":
    unittest.main()
