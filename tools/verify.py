"""Read local files only. Check a Steam Workshop download or this source mirror."""
import argparse
import hashlib
from pathlib import Path
import re
import stat
import sys

ROOT = Path(__file__).resolve().parents[1]
VERSION = "183.0"
WORKSHOP_COUNT = 539
SOURCE_COUNT = 318
MANIFEST_SHA256 = {
    "source": "e78fb10871db0316893b6545961f07cad53450e07a006444e7e585cb14312251",
    "workshop": "4c03b5f25be727080b013de64a4e629ab135e4ed53466e46c1893b03c050adb5",
}


def inventory(name):
    path = ROOT / "checksums" / f"{name}-{VERSION}.sha256"
    if not ordinary(path, False):
        raise ValueError("Expected an ordinary checksum file")
    raw = path.read_bytes()
    if name in MANIFEST_SHA256 and hashlib.sha256(raw).hexdigest() != MANIFEST_SHA256[name]:
        raise ValueError("Checksum list differs from this release")
    data = raw.decode("utf-8")
    files = {}
    seen = set()
    for line in data.splitlines():
        match = re.fullmatch(r"([0-9a-f]{64})  ([a-zA-Z0-9._+ /-]+)", line)
        if not match:
            raise ValueError("Malformed checksum line")
        digest, rel = match.groups()
        if (rel.casefold() in seen or
                any(not s or s.strip(". ") != s for s in rel.split("/"))):
            raise ValueError("Duplicate or unsafe path in inventory")
        seen.add(rel.casefold())
        files[rel] = digest
    if not files:
        raise ValueError("Empty inventory")
    if list(files) != sorted(files):
        raise ValueError("Inventory out of order")
    return files


def ordinary(path, directory):
    info = path.lstat()
    if getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
        return False
    return (stat.S_ISDIR if directory else stat.S_ISREG)(info.st_mode)


def checksum(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def verify(root, expected):
    if not ordinary(root, True):
        raise ValueError("Select an ordinary folder without a symlink or junction")
    pending = [root]
    seen = set()
    problems = []
    matched = 0
    while pending:
        for entry in pending.pop().iterdir():
            rel = entry.relative_to(root).as_posix()
            if ordinary(entry, True):
                pending.append(entry)
                continue
            seen.add(rel)
            if not ordinary(entry, False):
                problems.append(("LINK OR SPECIAL FILE", rel))
            elif rel not in expected:
                problems.append(("EXTRA", rel))
            elif checksum(entry) != expected[rel]:
                problems.append(("CHANGED", rel))
            else:
                matched += 1
    problems.extend(("MISSING", rel) for rel in expected.keys() - seen)
    for reason, rel in sorted(problems)[:24]:
        print(reason, ascii(rel))
    if len(problems) > 24:
        print("Additional differences:", len(problems) - 24)
    print(f"MyLitleOPT {VERSION} | {matched}/{len(expected)} match | {len(problems)} differences")
    return 1 if problems else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--source", action="store_true", help="Check the published workshop/ subtree")
    mode.add_argument("--workshop", type=Path, help="Workshop item directory ending in 3845476324")
    args = parser.parse_args()
    full, source = inventory("workshop"), inventory("source")
    if len(full) != WORKSHOP_COUNT or len(source) != SOURCE_COUNT or not source.items() <= full.items():
        raise ValueError("Unexpected or inconsistent inventories for this version")
    if args.source:
        return verify(ROOT / "workshop", source)
    return verify(args.workshop, full)


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError) as error:
        print("Cannot complete verification:", error, file=sys.stderr)
        sys.exit(2)
