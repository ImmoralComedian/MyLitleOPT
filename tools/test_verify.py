"""Offline checks with synthetic files. Run from the repository root."""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify


class VerificationTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.item = self.root / "source" / "test.txt"
        self.item.parent.mkdir()
        self.item.write_bytes(b"sample\r\n")
        self.files = {"source/test.txt": verify.checksum(self.item)}

    def test_exact(self):
        self.assertEqual(0, verify.verify(self.root, self.files))

    def test_modified(self):
        self.item.write_bytes(b"sample\n")
        self.assertEqual(1, verify.verify(self.root, self.files))

    def test_missing(self):
        self.item.rename(self.root / "different.txt")
        self.assertEqual(1, verify.verify(self.root, self.files))

    def test_extra(self):
        (self.root / "extra").write_bytes(b"")
        self.assertEqual(1, verify.verify(self.root, self.files))

    def test_manifests(self):
        source = verify.inventory("source")
        full = verify.inventory("workshop")
        self.assertEqual(len(source), verify.SOURCE_COUNT)
        self.assertEqual(len(full), verify.WORKSHOP_COUNT)
        self.assertLessEqual(source.items(), full.items())
        self.assertIn("payload/runtime/ui_compat/archive183.py", source)
        self.assertIn("MyLitleOPT-Setup.exe", full)
        self.assertNotIn("MyLitleOPT-Setup.exe", source)

    def test_modified_inventory(self):
        original = verify.ROOT
        folder = self.root / "checksums"
        folder.mkdir()
        filename = "source-" + verify.VERSION + ".sha256"
        data = (original / "checksums" / filename).read_bytes()
        (folder / filename).write_bytes(data.replace(b"  Check.cmd", b"  Other.cmd"))
        try:
            verify.ROOT = self.root
            with self.assertRaisesRegex(ValueError, "Checksum list differs"):
                verify.inventory("source")
        finally:
            verify.ROOT = original

    def test_paths(self):
        folder = self.root / "checksums"
        folder.mkdir()
        path = folder / ("test-" + verify.VERSION + ".sha256")
        original = verify.ROOT
        try:
            verify.ROOT = self.root
            for names in (["../outside"], ["/root"], ["C:/absolute"], ["file", "File"],
                          ["a/./b"], ["a./b"], ["b", "a"], ["a/ b"], ["a//b"]):
                with self.subTest(names=names):
                    path.write_text("".join("a" * 64 + "  " + name + "\n" for name in names))
                    with self.assertRaises(ValueError):
                        verify.inventory("test")
        finally:
            verify.ROOT = original


if __name__ == "__main__":
    unittest.main()
