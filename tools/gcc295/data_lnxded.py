"""Look for each engine object's .rodata and .data in retail cod_lnxded's, relocated fields masked.

Retail has no symbols, so there are no object boundaries in its data sections. Objects are taken in retail's
link order (the order of their .text, from match_lnxded.py's pairing), and each object's section is searched
for in retail's from where the previous one ended (at its alignment). An object found at once is in place;
one found further on leaves a gap (retail has data there the tree doesn't); one not found at all differs
(a constant, a string or a table). Small objects can match by chance, so read the gaps and misses, not the
count.

usage:
    python tools/gcc295/data_lnxded.py [-v] [--section .rodata|.data]
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML
import match as M
import sections as S


def find(hay, start, data, mask, window):
    """first offset >= START (within WINDOW) where DATA matches HAY outside MASK, or None."""
    if not data:
        return start
    # anchor on the longest unmasked run
    best, run, k0 = (0, 0), 0, 0
    for k in range(len(data) + 1):
        if k < len(data) and k not in mask:
            if run == 0:
                k0 = k
            run += 1
        else:
            if run > best[1]:
                best = (k0, run)
            run = 0
    a, n = best
    if n == 0:
        return start
    key = data[a:a + min(n, 64)]
    pos = hay.find(key, start + a)
    while pos != -1 and pos - a <= start + window:
        at = pos - a
        if at >= start and all(hay[at + k] == data[k] or k in mask for k in range(len(data))):
            return at
        pos = hay.find(key, pos + 1)
    return None


def symbol_at(e, secname, off):
    """name of the symbol in section SECNAME of E that covers OFF (or the nearest before it)."""
    idx = e.names.index(secname)
    best = None
    for name, val, size, info, shndx in e.symbols(".symtab"):
        if shndx == idx and name and val <= off and (best is None or val > best[1]):
            best = (name, val)
    return "%s+%#x" % (best[0], off - best[1]) if best else "?"


def show_diff(rel, name, retail, expected):
    obj = os.path.join(ML.OUT, os.path.splitext(rel)[0].replace("/", "_") + ".o")
    e = M.Elf(obj)
    data, align, mask = S.contents(e, name)
    sec = retail.e.sec(name)
    hay = retail.e.d[sec[4]:sec[4] + sec[5]]
    shown = 0
    k = 0
    while k < len(data) and shown < 8:
        if k not in mask and data[k] != hay[expected + k]:
            print("   %s %s+%#x (%s): ours %s | retail %s" % (rel, name, k, symbol_at(e, name, k),
                  data[k:k + 24].hex(), hay[expected + k:expected + k + 24].hex()))
            print("        ours   %r" % data[max(0, k - 8):k + 40])
            print("        retail %r" % hay[expected + max(0, k - 8) - k + k:expected + k + 40])
            shown += 1
            k += 24
        else:
            k += 1


def main():
    verbose = "-v" in sys.argv
    diff = sys.argv[sys.argv.index("--diff") + 1] if "--diff" in sys.argv else None
    sections = [sys.argv[sys.argv.index("--section") + 1]] if "--section" in sys.argv else [".rodata", ".data"]
    retail = ML.Retail()
    units = ML.analyse(ML.sources(), ML.FLAGS, retail, None)
    # link order: by the lowest retail address any of the unit's functions paired with
    order = []
    for u in units:
        pcs = [pc for n, b, m, pc, st in u.rows if pc is not None and st == "match"]
        if pcs:
            order.append((min(pcs), u.rel))
    order.sort()
    for name in sections:
        sec = retail.e.sec(name)
        hay = retail.e.d[sec[4]:sec[4] + sec[5]]
        pos, placed, gaps, missing = 0, 0, 0, []
        print("== %s (%d bytes in retail)" % (name, len(hay)))
        for _, rel in order:
            obj = os.path.join(ML.OUT, os.path.splitext(rel)[0].replace("/", "_") + ".o")
            if not os.path.exists(obj):
                continue
            e = M.Elf(obj)
            data, align, mask = S.contents(e, name)
            if not data:
                continue
            start = (pos + align - 1) // align * align
            at = find(hay, start, data, mask, 0x200)
            if at is None:
                # anywhere in the section: then only this object is off, not every one after it
                at = find(hay, 0, data, mask, len(hay))
                if at is not None:
                    print("   %-30s %6d bytes  found at %#x, away from %#x" % (rel, len(data), sec[3] + at, sec[3] + start))
                    pos = at + len(data)
                    continue
            if at is None:
                missing.append((rel, len(data), start))
                if diff and rel == diff:
                    show_diff(rel, name, retail, start)
                if verbose:
                    print("   %-30s %6d bytes  NOT FOUND near %#x" % (rel, len(data), sec[3] + start))
                pos = start + len(data)
                continue
            if at == start:
                placed += 1
                if verbose:
                    print("   %-30s %6d bytes  at %#x" % (rel, len(data), sec[3] + at))
            else:
                gaps += 1
                print("   %-30s %6d bytes  at %#x after a %d-byte gap" % (rel, len(data), sec[3] + at, at - start))
            pos = at + len(data)
        for rel, size, start in missing:
            print("   %-30s %6d bytes  not found (expected near %#x)" % (rel, size, sec[3] + start))
        print("   %d objects in place, %d after a gap, %d not found; %d of %d bytes reached" % (
            placed, gaps, len(missing), pos, len(hay)))


if __name__ == "__main__":
    main()
