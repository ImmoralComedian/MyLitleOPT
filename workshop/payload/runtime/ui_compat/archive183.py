"""Read-only, bounded ZIP32 view of a playset provider. No extraction or imports."""
import hashlib
import io
import os
from pathlib import Path, PurePath, PurePosixPath
import stat
from struct import Struct, error as StructError
from types import SimpleNamespace
import unicodedata
import zlib


_END = Struct('<4s4H2IH')
_CENTRAL = Struct('<4s6H3I5H2I')
_LOCAL = Struct('<4s5H3I2H')
_EXTRA = Struct('<HH')
_DESCRIPTOR = Struct('<III')
_LIMIT = 16 << 20
_INVALID = 'Unverified ZIP archive'
_ERRORS = (OSError, ValueError, RuntimeError, OverflowError, StructError, zlib.error)


def _check(test):
    if not test:
        raise ValueError(_INVALID)


def _identity(s):
    _check(stat.S_ISREG(s.st_mode) and not getattr(s, 'st_file_attributes', 0) & 0x400)
    _check(_END.size <= s.st_size < 0xffffffff)
    return s.st_dev, s.st_ino, s.st_size, s.st_mtime_ns, getattr(s, 'st_birthtime_ns', None)


def _parts(name):
    # Validate raw ZIP names before any filesystem or path normalization.
    _check(0 < len(name) <= 1024 and '\\' not in name and ':' not in name)
    parts = name.split('/')
    _check(len(parts) <= 32)
    for part in parts:
        _check(0 < len(part) <= 255 and part == part.rstrip('. ') and not os.path.isreserved(part))
        _check(unicodedata.normalize('NFC', part) == part)
    return tuple(parts)


def _extra(raw):
    # Only metadata with no bearing on the path, compression or size.
    i = 0
    while i < len(raw):
        tag, length = _EXTRA.unpack_from(raw, i)
        _check(tag in (0x000a, 0x5455, 0x5855, 0x7855, 0x7875))
        i += _EXTRA.size + length
    _check(i == len(raw))


def _directory(f, length):
    # Bound allocation before parsing a single entry. No multi-disk, ZIP64,
    # executable prefix, hidden records, or trailing data after the comment.
    size = min(length, _END.size + 65535)
    f.seek(length - size)
    tail = f.read(size)
    i = tail.rfind(b'PK\x05\x06')
    _check(i >= 0 and len(tail) == size)
    _, disk, start, count, total, n, offset, comment = _END.unpack_from(tail, i)
    _check(disk == start == 0 and 0 < count == total <= 32768)
    _check(count * _CENTRAL.size <= n <= 8 << 20)
    _check(i + _END.size + comment == size and offset + n == length - size + i)
    f.seek(offset)
    raw = f.read(n)
    _check(len(raw) == n)
    return offset, count, raw


def _entries(raw, count):
    i = 0
    for _ in range(count):
        (sig, _, version, flags, method, _, _, crc, packed, size, n, extra,
         comment, disk, _, attrs, offset) = _CENTRAL.unpack_from(raw, i)
        i += _CENTRAL.size
        _check(sig == b'PK\x01\x02' and not disk and version <= 20)
        _check(method in (0, 8) and not flags & ~(0x808 if method == 0 else 0x80e))
        _check(size < 0xffffffff and (method or packed == size))
        _check(0 < n <= 1024 and i + n + extra + comment <= len(raw))
        name = raw[i:i+n]
        _extra(raw[i+n:i+n+extra])
        i += n + extra + comment
        directory = name.endswith(b'/')
        # Reject aliases (including non-UTF8 high bytes), symlinks, devices,
        # volume labels and conflicting directory flags.
        kind = stat.S_IFDIR if directory else stat.S_IFREG
        _check(stat.S_IFMT(attrs >> 16) in (0, kind) and not attrs & 0x408)
        _check((directory and not size and not crc) or (not directory and not attrs & 16))
        parts = _parts(name.decode('utf-8' if flags & 0x800 else 'ascii').removesuffix('/'))
        yield offset, parts, directory, name, flags, method, (crc, packed, size)
    _check(i == len(raw))


def _index(f, offset, count, raw):
    # Validate both sets of names. A foreign file must never be overlooked
    # because the game and our reader disagree on the name in its header.
    files, children, names, seen = {}, {(): []}, {(): ()}, set()
    pos = 0
    for start, parts, directory, name, flags, method, sizes in sorted(_entries(raw, count)):
        _check(start == pos)
        f.seek(pos)
        sig, _, bits, fmt, _, _, crc, packed, size, n, extra = _LOCAL.unpack(f.read(_LOCAL.size))
        _check(sig == b'PK\x03\x04' and (bits, fmt) == (flags, method))
        _check(n == len(name) and f.read(n) == name and extra <= 4096)
        _extra(f.read(extra))
        begin = f.tell()
        pos = begin + sizes[1]
        _check(pos <= offset)
        if flags & 8:
            _check((crc, packed, size) in ((0, 0, 0), sizes))
            f.seek(pos)
            first = f.read(4)
            data = f.read(12) if first == b'PK\x07\x08' else first + f.read(8)
            _check(_DESCRIPTOR.unpack(data) == sizes)
            pos = f.tell()
        else:
            _check((crc, packed, size) == sizes)
        key = ()
        for depth, part in enumerate(parts, 1):
            parent, key = key, key + (part.casefold(),)
            _check(parent in children)
            if key not in names:
                _check(len(names) < 65536)
                children[parent].append(key)
                names[key] = parts[:depth]
                if directory or depth < len(parts):
                    children[key] = []
            _check(names[key] == parts[:depth])
        _check(key not in seen and (key in children) == directory)
        seen.add(key)
        if not directory:
            files[key] = (begin, method, *sizes)
    _check(pos == offset)
    return files, children, names


class _Tree:
    def __init__(self, path):
        _check(not str(path).startswith(('\\\\', '//')))
        self.path = path.absolute()
        _check(self.path.resolve() == self.path and not os.path.isreserved(self.path))
        _check(not any(p.is_symlink() or p.is_junction() for p in self.path.parents))
        before = _identity(self.path.lstat())
        with self.path.open('rb') as f:
            _check(_identity(os.fstat(f.fileno())) == before)
            offset, count, raw = _directory(f, before[2])
            self.files, self.children, self.names = _index(f, offset, count, raw)
            _check(_identity(os.fstat(f.fileno())) == before)
        _check(_identity(self.path.lstat()) == before)
        self.stamp = before, hashlib.sha256(raw).digest()
        self.remaining = 256 << 20

    def read(self, key):
        begin, method, crc, packed, size = self.files[key]
        _check(size <= min(_LIMIT, self.remaining) and packed <= _LIMIT + 65536)
        self.remaining -= size
        # Only the selected payload. Never trust a ZIP size as an unbounded
        # allocation, or a truncated output as proof of end of stream.
        old = self.stamp[0]
        with self.path.open('rb') as f:
            _check(_identity(os.fstat(f.fileno())) == old)
            f.seek(begin)
            data = f.read(packed)
            _check(len(data) == packed and _identity(os.fstat(f.fileno())) == old)
        if method:
            decoder = zlib.decompressobj(-15)
            data = decoder.decompress(data, size + 1)
            _check(decoder.eof and not decoder.unconsumed_tail and not decoder.unused_data)
        _check(len(data) == size and zlib.crc32(data) == crc)
        return data


class _Node:
    __slots__ = ('_tree', '_key')

    def __init__(self, tree, key=()):
        self._tree, self._key = tree, key

    @property
    def stamp(self):
        return self._tree.stamp

    def __hash__(self):
        return hash((self._tree.path, self.stamp, self._key))

    def __eq__(self, other):
        return (isinstance(other, _Node) and self._key == other._key and
                self._tree.path == other._tree.path and self.stamp == other.stamp)

    def __truediv__(self, relative):
        text = relative.as_posix() if isinstance(relative, PurePath) else relative
        return _Node(self._tree, self._key + tuple(s.casefold() for s in _parts(text)))

    @property
    def parent(self):
        return _Node(self._tree, self._key[:-1])

    @property
    def name(self):
        return self._tree.names.get(self._key, self._key)[-1] if self._key else ''

    @property
    def suffix(self):
        return PurePosixPath(self.name).suffix

    def relative_to(self, other):
        n = len(other._key)
        _check(n <= len(self._key) and _Node(self._tree, self._key[:n]) == other)
        return PurePosixPath(*self._tree.names.get(self._key, self._key)[n:])

    def is_relative_to(self, other):
        return (isinstance(other, _Node) and self._tree is other._tree and
                self._key[:len(other._key)] == other._key)

    def resolve(self):
        return self

    def is_junction(self):
        return False

    is_symlink = is_junction

    def exists(self):
        return self._key in self._tree.names

    def is_file(self):
        return self._key in self._tree.files

    def is_dir(self):
        return self._key in self._tree.children

    def stat(self):
        if not self.exists():
            raise FileNotFoundError('Missing ZIP member')
        return SimpleNamespace(st_size=self._tree.files[self._key][-1] if self.is_file() else 0)

    def iterdir(self):
        if not self.is_dir():
            raise NotADirectoryError('Expected ZIP folder')
        for key in self._tree.children[self._key]:
            yield _Node(self._tree, key)

    def glob(self, pattern):
        _check(pattern in ('*.txt', '*', '*_l_russian.yml'))
        if self.is_dir():
            for child in self.iterdir():
                if child.name.casefold().endswith(pattern[1:]):
                    yield child

    def rglob(self, pattern):
        yield from self.glob(pattern)
        if self.is_dir():
            for child in self.iterdir():
                if child.is_dir():
                    yield from child.rglob(pattern)

    def read_bytes(self):
        if not self.is_file():
            raise FileNotFoundError('Missing ZIP member')
        try:
            return self._tree.read(self._key)
        except _ERRORS:
            raise ValueError(_INVALID) from None

    def read_text(self, encoding='utf-8'):
        return self.read_bytes().decode(encoding)

    def open(self, mode):
        _check(mode == 'rb')
        return io.BufferedReader(io.BytesIO(self.read_bytes()))


def open_root(path):
    try:
        return _Node(_Tree(Path(path)))
    except _ERRORS:
        raise ValueError(_INVALID) from None
