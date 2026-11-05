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


def ranges(b, data, at, mask):
    """[(start, end)] of the offsets in B that differ from DATA at AT."""
    out = []
    i = 0
    while i < len(b):
        if i not in mask and (at + i >= len(data) or b[i] != data[at + i]):
            k = i
            while k < len(b) and k not in mask and (at + k >= len(data) or b[k] != data[at + k]):
                k += 1
            out.append((i, k))
            i = k
        else:
            i += 1
    return out


def show(b):
    return repr(bytes(b[:48]))[2:-1]


def compare(name, objs, retail, R, verbose):
    """Lay the objects out from where the first one starts in retail."""
    r = retail.sec(name)
    data = None if r[1] == 8 else retail.d[r[4]:r[4] + r[5]]
    print("%s: retail %#x bytes" % (name, r[5]))
    placed = same = 0
    cursor = None
    first = 0
    for src, ordered in objs:
        e = M.Elf(ordered)
        b, align, mask = contents(e, name)
        if not b:
            continue
        if cursor is None:
            cursor = first = (locate(data, b, mask) or 0) if data else 0
        cursor = (cursor + align - 1) & ~(align - 1)
        n = 0
        diffs = []
        if data:
            diffs = ranges(b, data, cursor, mask)
            n = len(b) - sum(k - i for i, k in diffs)
        placed += len(b)
        same += n
        if verbose or n != len(b):
            print("  %-28s at %#7x  %6d bytes  %6d same" % (os.path.basename(src), cursor, len(b), n))
            if verbose:
                for i, k in diffs[:12]:
                    print("      %#6x..%#6x  ours %s" % (i, k, show(b[i:k])))
                    print("      %16s  retail %s" % ("", show(data[cursor + i:cursor + k])))
        cursor += len(b)
    print("  objects cover %#x..%#x of %#x; %d of %d bytes the same (%.2f%%)" % (first, cursor, r[5], same, placed, 100.0 * same / max(placed, 1)))


def locate(data, b, mask):
    """Where the first object's bytes start in retail."""
    i = 0
    while i < len(b) and any((i + k) in mask for k in range(8)):
        i += 1
    at = data.find(b[i:i + 8])
    return at - i if at >= i else None


def frames(e):
    """{.text offset: FDE bytes after its pc fields} of an object or retail's .eh_frame."""
    if ".eh_frame" not in e.names:
        return {}
    sec = e.sec(".eh_frame")
    d = e.d[sec[4]:sec[4] + sec[5]]
    out = {}
    at = 0
    while at + 8 <= len(d):
        n = struct.unpack_from("<I", d, at)[0]
        if not n:
            break
        if struct.unpack_from("<I", d, at + 4)[0]:
            pc, size = struct.unpack_from("<II", d, at + 8)
            out[pc] = (size, d[at + 16:at + 4 + n])
        at += 4 + n
    return out


def compare_frames(objs, retail, R):
    """Every function's unwind frame against retail's: stack adjustments and register saves, byte for
    byte, as it records where each one happens."""
    theirs = frames(retail)
    total = same = 0
    bad = []
    for src, obj in objs:
        e = M.Elf(obj)
        ours = frames(e)
        for off, name, size, glob in O.object_layout(obj):
            if name not in R:
                continue
            total += 1
            f = ours.get(off)
            g = theirs.get(R[name][0])
            if f and g and f == g:
                same += 1
            else:
                bad.append((os.path.basename(src), name, f[0] if f else None, g[0] if g else None))
    print(".eh_frame: %d of %d functions' frames the same" % (same, total))
    for b in bad[:30]:
        print("  %-24s %-34s size ours %s retail %s" % b)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--section", action="append")
    a = ap.parse_args()
    R = M.retail_funcs()
    objs = link_order(R, a.files or M.game_sources())
    retail = M.Elf(M.RETAIL)
    for name in a.section or [".text", ".rodata", ".data", ".bss", ".eh_frame"]:
        if name == ".eh_frame":
            compare_frames(objs, retail, R)
        else:
            compare(name, objs, retail, R, a.v)


if __name__ == "__main__":
    main()
