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
        self.assertLessEqual(verify.inventory("source").items(), verify.inventory("workshop").items())

    def test_paths(self):
        folder = self.root / "checksums"
        folder.mkdir()
        path = folder / ("test-" + verify.VERSION + ".sha256")
        original = verify.ROOT
        try:
            verify.ROOT = self.root
            for names in (["../outside"], ["/root"], ["C:/absolute"], ["file", "File"], ["a/./b"], ["a./b"]):
                with self.subTest(names=names):
                    path.write_text("".join("a" * 64 + "  " + name + "\n" for name in names))
                    with self.assertRaises(ValueError):
                        verify.inventory("test")
        finally:
            verify.ROOT = original


if __name__ == "__main__":
    unittest.main()
