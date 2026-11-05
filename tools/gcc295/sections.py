"""Compare whole sections with retail, object by object, in retail's link order.

match.py and order.py look at functions. This lays out each object's .text, .rodata and .data the
way ld would (in link order, each at its section's alignment) and compares the result with retail,
with relocated fields masked. It stands in for a matching link until there is one.

usage:
    python tools/gcc295/sections.py [-v] [--section .rodata] [files...]
"""
import argparse
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import order as O


def relocated(e, name):
    """Offsets in section NAME that a relocation will overwrite."""
    out = set()
    rel = ".rel" + name
    if rel in e.names:
        r = e.sec(rel)
        for k in range(0, r[5], 8):
            off = struct.unpack_from("<I", e.d, r[4] + k)[0]
            out.update(range(off, off + 4))
    return out


def contents(e, name):
    """(bytes, alignment, offsets to mask) of section NAME; (b"", 1, set()) if the object has none."""
    if name not in e.names:
        return b"", 1, set()
    s = e.sec(name)
    if s[1] == 8:  # SHT_NOBITS
        return b"\0" * s[5], max(s[8], 1), set()
    return e.d[s[4]:s[4] + s[5]], max(s[8], 1), relocated(e, name)


def link_order(R, sources):
    """[(source, object)] sorted by where retail has each object's functions."""
    objs = []
    for src in sources:
        obj = O.laid_out(src, R)
        if not obj:
            print("failed:", src)
            continue
        lay = [n for o, n, s, g in O.object_layout(obj) if n in R]
        objs.append((min(R[n][0] for n in lay) if lay else None, src, obj))
    known = sorted((a, s, o) for a, s, o in objs if a is not None)
    # an object with no functions goes by name: ld gets them alphabetically
    for a, s, o in objs:
        if a is None:
            base = os.path.basename(s)
            k = next((i for i, row in enumerate(known) if os.path.basename(row[1]) > base), len(known))
            known.insert(k, (0, s, o))
    return [(s, o) for a, s, o in known]


def compare(name, objs, retail, R, verbose):
    r = retail.sec(name)
    if r[1] == 8:
        data = None
    else:
        data = retail.d[r[4]:r[4] + r[5]]
    total = r[5]
    print("%s: retail %#x bytes" % (name, total))
    placed = same = 0
    cursor = None
    rows = []
    for src, obj in objs:
        e = M.Elf(obj)
        b, align, mask = contents(e, name)
        if not b:
            continue
        if cursor is None:
            cursor = locate(data, b, mask) if data else 0
            if cursor is None:
                cursor = 0
            first = cursor
        cursor = (cursor + align - 1) & ~(align - 1)
        n = 0
        if data:
            n = sum(1 for i in range(len(b)) if i in mask or (cursor + i < len(data) and b[i] == data[cursor + i]))
        rows.append((os.path.basename(src), cursor, len(b), n))
        if name == ".text":
            lay = [(o, m) for o, m, sz, g in O.object_layout(obj) if m in R]
            if lay and data:
                o, m = lay[0]
                drift = cursor + o - (R[m][0] - r[3])
                if drift:
                    rows[-1] = rows[-1] + ("drift %+d" % drift,)
        placed += len(b)
        same += n
        cursor += len(b)
    for row in rows:
        base, at, size, n = row[:4]
        if verbose or n != size:
            print("  %-28s at %#7x  %6d bytes  %6d same  %s %s" % (base, at, size, n, "" if n == size else "%.1f%%" % (100.0 * n / size), row[4] if len(row) > 4 else ""))
    print("  objects cover %#x..%#x of %#x; %d of %d bytes the same (%.2f%%)" % (first, cursor, total, same, placed, 100.0 * same / max(placed, 1)))


def locate(data, b, mask):
    """Where the first object's bytes start in retail."""
    i = 0
    while i < len(b) and any((i + k) in mask for k in range(8)):
        i += 1
    at = data.find(b[i:i + 8])
    return at - i if at >= i else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--section", action="append")
    a = ap.parse_args()
    R = M.retail_funcs()
    objs = link_order(R, a.files or M.game_sources())
    retail = M.Elf(M.RETAIL)
    for name in a.section or [".text", ".rodata", ".data", ".bss"]:
        compare(name, objs, retail, R, a.v)


if __name__ == "__main__":
    main()
