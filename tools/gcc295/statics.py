"""Compare the static functions, which match.py cannot see.

Retail's .dynsym names only exported functions, so a static function has no symbol to compare by.
This finds them in the gaps between exported functions (each starts with push %ebp on a 4-byte
boundary after the previous one's ret) and looks for a byte match among the same file's statics, with relocated
fields masked. Each static is placed at the mod 16 of every candidate, because padding depends on
the address.

usage:
    python tools/gcc295/statics.py [files...] [-v]
"""
import argparse
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import order as O

PADDING = (b"\x90", b"\x89\xf6", b"\x8d\x76\x00", b"\x8d\x74\x26\x00", b"\x90\x8d\x74\x26\x00",
           b"\x8d\xb6\x00\x00\x00\x00", b"\x8d\xb4\x26\x00\x00\x00\x00")


def is_padding(b):
    while b:
        for p in sorted(PADDING, key=len, reverse=True):
            if b.startswith(p):
                b = b[len(p):]
                break
        else:
            return False
    return True


def starts_function(data, p, lo):
    """push %ebp with the frame set up close behind (scheduling can move a load ahead of it),
    at the start of a gap or after a ret and its padding."""
    if data[p] != 0x55 or b"\x89\xe5" not in data[p + 1:p + 20]:
        return False
    if p == lo or is_padding(data[lo:p]):
        return True
    return any(data[q] == 0xc3 and is_padding(data[q + 1:p]) for q in range(max(lo, p - 8), p))


def retail_unnamed(R):
    """[(address, bytes)] for the functions between exported ones, padding included."""
    e = M.Elf(M.RETAIL)
    text = e.sec(".text")
    base, off, size = text[3], text[4], text[5]
    data = e.d[off:off + size]
    named = sorted((v[0], len(v[1])) for v in R.values())
    out = []
    for (a, n), (b, _) in zip(named, named[1:] + [(base + size, 0)]):
        lo, hi = a + n - base, b - base
        starts = [p for p in range(lo + (-(base + lo) % 4), hi, 4) if starts_function(data, p, lo)]
        for s, t in zip(starts, starts[1:] + [hi]):
            out.append((base + s, data[s:t]))
    return out


def static_funcs(obj):
    """{name: (offset, bytes, mask)} for local functions, with the relocated fields masked."""
    e = M.Elf(obj)
    relocs = set()
    if ".rel.text" in e.names:
        rel = e.sec(".rel.text")
        import struct
        for k in range(0, rel[5], 8):
            off = struct.unpack_from("<I", e.d, rel[4] + k)[0]
            relocs.update(range(off, off + 4))
    text = e.sec(".text")
    out = {}
    for name, val, size, info, shndx in e.symbols(".symtab"):
        if (info & 15) == 2 and size and (info >> 4) == 0:
            b = e.d[text[4] + val:text[4] + val + size]
            out[name] = (val, b, {o - val for o in relocs if val <= o < val + size} | M.local_call_fields(b))
    return out


def same(b, mask, r):
    return len(r) >= len(b) and all(b[i] == r[i] or i in mask for i in range(len(b))) and is_padding(r[len(b):])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    R = M.retail_funcs(True)
    unnamed = retail_unnamed(R)
    print("%d retail static functions, %d bytes" % (len(unnamed), sum(len(b) for _, b in unnamed)))
    total_ours = total_match = bytes_match = 0
    used = set()
    for src in a.files or M.game_sources():
        obj = M.compile_one(src, M.DEFAULT_FLAGS, False, None, ".whole")
        if not obj:
            continue
        funcs = static_funcs(obj)
        layout = [n for o, n, s, g in O.object_layout(obj) if g and n in R]
        if not layout:
            continue
        lo = min(R[n][0] for n in layout)
        hi = max(R[n][0] + len(R[n][1]) for n in layout)
        base = os.path.basename(src)
        # statics can sit just before the first exported function or after the last
        near = [(x, b) for x, b in unnamed if lo - 0x3000 <= x <= hi + 0x3000]
        matched, missing = 0, []
        for name, (val, b, mask) in funcs.items():
            for x, r in near:
                if x not in used and same(b, mask, r):
                    used.add(x)
                    matched += 1
                    bytes_match += len(b)
                    break
            else:
                missing.append("%s(%d)" % (name, len(b)))
        total_ours += len(funcs)
        total_match += matched
        print("%-26s %4d statics, %4d match" % (base, len(funcs), matched))
        if a.v and missing:
            print("    " + " ".join(missing))
    print("\n%d of our statics match, %d bytes; %d retail statics unmatched"
          % (total_match, bytes_match, len(unnamed) - len(used)))
    if a.v:
        rest = [(x, len(b)) for x, b in unnamed if x not in used]
        print("unmatched retail: " + " ".join("%#x(%d)" % r for r in rest))


if __name__ == "__main__":
    main()
