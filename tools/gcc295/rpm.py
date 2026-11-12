"""Extract an RPM (v3, as Red Hat 6.x made them) without rpm2cpio: the lead, the signature header (padded to
8 bytes) and the main header are skipped, and the gzip or bzip2 cpio "newc" payload after them is unpacked.

usage:
    python tools/gcc295/rpm.py PACKAGE.rpm OUTDIR [--list]

Paths are kept relative (a leading "./" or "/" is dropped) and must stay inside OUTDIR. Only regular files,
directories and symbolic links (written as small text files holding the target, since Windows can't be relied
on for links) are created.
"""
import bz2
import gzip
import os
import struct
import sys


def payload(data):
    if data[:4] != b"\xed\xab\xee\xdb":
        raise SystemExit("not an RPM")
    off = 96

    def header(off):
        if data[off:off + 3] != b"\x8e\xad\xe8":
            raise SystemExit("bad header at %#x" % off)
        n, size = struct.unpack_from(">II", data, off + 8)
        return off + 16 + n * 16 + size

    off = header(off)
    off = (off + 7) & ~7
    off = header(off)
    body = data[off:]
    if body[:2] == b"\x1f\x8b":
        return gzip.decompress(body)
    if body[:3] == b"BZh":
        return bz2.decompress(body)
    raise SystemExit("unknown payload compression")


def entries(cpio):
    off = 0
    while True:
        if cpio[off:off + 6] not in (b"070701", b"070702"):
            raise SystemExit("bad cpio header at %#x" % off)
        f = [int(cpio[off + 6 + 8 * i:off + 14 + 8 * i], 16) for i in range(13)]
        mode, filesize, namesize = f[1], f[6], f[11]
        name = cpio[off + 110:off + 110 + namesize - 1].decode("latin1")
        off = (off + 110 + namesize + 3) & ~3
        body = cpio[off:off + filesize]
        off = (off + filesize + 3) & ~3
        if name == "TRAILER!!!":
            return
        yield name, mode, body


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) != 2:
        raise SystemExit(__doc__)
    pkg, out = args
    cpio = payload(open(pkg, "rb").read())
    root = os.path.abspath(out)
    for name, mode, body in entries(cpio):
        rel = name.lstrip("./").lstrip("/")
        kind = mode & 0o170000
        if "--list" in sys.argv:
            print("%06o %8d %s" % (mode, len(body), rel))
            continue
        dest = os.path.abspath(os.path.join(root, rel))
        if not dest.startswith(root + os.sep) and dest != root:
            raise SystemExit("path escapes the output directory: " + name)
        if kind == 0o040000:
            os.makedirs(dest, exist_ok=True)
        elif kind in (0o100000, 0o120000):
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            with open(dest, "wb") as fh:
                fh.write(body)


if __name__ == "__main__":
    main()
