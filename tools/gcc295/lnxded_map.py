"""Map retail cod_lnxded, which has no symbols, from what its link left behind.

ld 2.9.1 doesn't merge .eh_frame, so each object compiled with exceptions adds a CIE followed by one
FDE per function. That gives the link order, each object's .text range, and every function's address
and size. .comment gives the object count. Objects with no frames (the NASM one, crt1) show up as
gaps. Strings each object refers to help name it: see --strings.

usage:
    python tools/gcc295/lnxded_map.py [-v] [--strings]
"""
import argparse
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M

RETAIL = os.path.join(os.environ.get("COD1_RETAIL_DIR") or os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "CoD1symbols", "1.1", "Linux"), "cod_lnxded")


def frames(e):
    """[(CIE offset, [(pc, size)])] in link order."""
    s = e.sec(".eh_frame")
    d = e.d[s[4]:s[4] + s[5]]
    out = []
    at = 0
    while at + 8 <= len(d):
        n = struct.unpack_from("<I", d, at)[0]
        if not n:
            break
        if struct.unpack_from("<I", d, at + 4)[0] == 0:
            out.append((at, []))
        else:
            pc, size = struct.unpack_from("<II", d, at + 8)
            out[-1][1].append((pc, size))
        at += 4 + n
    return out


def text_strings(e, lo, hi):
    """Strings in .rodata that code in [lo, hi) loads by absolute address (non-PIC executable)."""
    t = e.sec(".text")
    r = e.sec(".rodata")
    code = e.d[t[4] + lo - t[3]:t[4] + hi - t[3]]
    found = []
    for i in range(len(code) - 3):
        v = struct.unpack_from("<I", code, i)[0]
        if r[3] <= v < r[3] + r[5]:
            o = r[4] + v - r[3]
            end = e.d.find(b"\0", o, o + 120)
            if end > o + 3:
                b = e.d[o:end]
                if all(32 <= c < 127 or c in (9, 10) for c in b):
                    found.append(b.decode())
    return found


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-v", action="store_true", help="list every function")
    ap.add_argument("--strings", action="store_true", help="show a few strings from each object")
    a = ap.parse_args()
    e = M.Elf(RETAIL)
    fr = frames(e)
    t = e.sec(".text")
    print(".text %#x..%#x, %d CIEs, %d functions" % (t[3], t[3] + t[5], len(fr), sum(len(f) for c, f in fr)))
    prev = t[3]
    for i, (c, f) in enumerate(fr):
        if not f:
            print("%3d  (no functions)" % i)
            continue
        lo, hi = f[0][0], f[-1][0] + f[-1][1]
        if lo - prev >= 16:
            print("     gap %#x..%#x (%d bytes): no frames" % (prev, lo, lo - prev))
        ordered = all(f[k][0] <= f[k + 1][0] for k in range(len(f) - 1))
        print("%3d  %#x..%#x %7d bytes %4d functions%s" % (i, lo, hi, hi - lo, len(f), "" if ordered else " (out of order)"))
        if a.strings:
            seen = []
            for s in text_strings(e, lo, hi):
                if s not in seen:
                    seen.append(s)
            print("       ", " | ".join(x.strip()[:34] for x in seen[:7]))
        if a.v:
            for pc, size in f:
                print("       %#x %d" % (pc, size))
        prev = hi
    if t[3] + t[5] - prev >= 16:
        print("     gap %#x..%#x (%d bytes): no frames" % (prev, t[3] + t[5], t[3] + t[5] - prev))


if __name__ == "__main__":
    main()
