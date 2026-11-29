import contextlib
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("apply_source", ROOT / "apply.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

class ApplyTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.base = Path(self.temp.name)
        self.package = self.base / "package"
        self.target = self.base / "upstream"
        (self.package / "overlay").mkdir(parents=True)
        self.target.mkdir()
        self.manifest = {"upstream_commit": "abc123", "files": []}
        for name, old, new in [("a.txt", "old", "new"), ("b.txt", "before", "after"), ("c.txt", None, "added")]:
            if old is not None:
                (self.target / name).write_text(old, encoding="utf-8")
            (self.package / "overlay" / name).write_text(new, encoding="utf-8")
            digest = lambda s: hashlib.sha256(s.encode()).hexdigest()
            self.manifest["files"].append({"path": name, "original_sha256": digest(old) if old is not None else None, "modified_sha256": digest(new)})
        (self.package / "manifest.json").write_text(json.dumps(self.manifest), encoding="utf-8")
    def invoke(self, *args, head="abc123"):
        with patch.object(module, "ROOT", self.package), patch.object(module.subprocess, "check_output", return_value=head), patch.object(sys, "argv", ["apply.py", str(self.target), *args]), contextlib.redirect_stdout(io.StringIO()):
            module.main()
    def test_apply_and_repeat(self):
        self.invoke()
        self.assertEqual((self.target / "a.txt").read_text(), "new")
        self.assertEqual((self.target / "c.txt").read_text(), "added")
        self.invoke()
    def test_check_is_read_only(self):
        self.invoke("--check")
        self.assertEqual((self.target / "a.txt").read_text(), "old")
        self.assertFalse((self.target / "c.txt").exists())
    def test_revision_mismatch(self):
        with self.assertRaises(RuntimeError): self.invoke(head="different")
        self.assertEqual((self.target / "a.txt").read_text(), "old")
    def test_user_changes_are_preserved_and_no_partial_apply(self):
        (self.target / "b.txt").write_text("user edit")
        with self.assertRaises(RuntimeError): self.invoke()
        self.assertEqual((self.target / "a.txt").read_text(), "old")
        self.assertEqual((self.target / "b.txt").read_text(), "user edit")
    def test_corrupt_overlay_rejected(self):
        (self.package / "overlay" / "c.txt").write_text("wrong")
        with self.assertRaises(RuntimeError): self.invoke()
        self.assertEqual((self.target / "a.txt").read_text(), "old")
    def test_added_file_collision(self):
        (self.target / "c.txt").write_text("existing")
        with self.assertRaises(RuntimeError): self.invoke()
        self.assertEqual((self.target / "c.txt").read_text(), "existing")
    def test_path_escape_rejected(self):
        self.manifest["files"][0]["path"] = "../escape"
        (self.package / "manifest.json").write_text(json.dumps(self.manifest))
        with self.assertRaises(RuntimeError): self.invoke()

if __name__ == "__main__": unittest.main()
