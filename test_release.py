"""Test release policy with inert input and mocked Windows services."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest
from unittest.mock import patch
import pack_windows as release


class ReleaseTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(tmp.name)
        Path("MovaSource.exe").write_bytes(b"test data")
        self.target = Path("dist/MovaSource.zip")
        self.target.parent.mkdir()
        self.target.write_bytes(b"previous")

    def tearDown(self):
        self.assertEqual(self.target.read_bytes(), b"previous")
        self.assertFalse(self.target.with_suffix(".zip.sha256").exists())

    @patch.object(release.sys, "platform", "win32")
    @patch.object(subprocess, "run", side_effect=subprocess.CalledProcessError(1, "signtool"))
    def test_bad_signature(self, run):
        with self.assertRaises(subprocess.CalledProcessError):
            release.package()
        self.assertEqual(run.call_args.args[0][:3], ["signtool.exe", "verify", "/pa"])
        self.assertTrue(run.call_args.kwargs["check"])

    @patch.dict(os.environ, {"ProgramFiles": "programs"})
    @patch.object(release, "verify_signed")
    @patch.object(subprocess, "run")
    def test_no_explicit_clean_result(self, run, signature):
        run.return_value.stdout = b"Scan completed. Remediated."
        with self.assertRaisesRegex(RuntimeError, "clean Defender"):
            release.package()

    @patch.object(release, "verify_signed")
    @patch.object(subprocess, "run")
    @patch.object(release, "scan", side_effect=[None, RuntimeError("archive blocked")])
    def test_archive_blocked(self, scan, run, signature):
        with self.assertRaisesRegex(RuntimeError, "archive blocked"):
            release.package()
        self.assertEqual(scan.call_args.args[0].name, "MovaSource.zip")
        self.assertEqual(list(self.target.parent.iterdir()), [self.target])

    @patch.object(release, "verify_signed")
    @patch.object(subprocess, "run")
    def test_modified_input(self, run, signature):
        with patch.object(release, "scan", side_effect=lambda p: p.write_bytes(b"other")):
            with self.assertRaisesRegex(RuntimeError, "changed"):
                release.package()
