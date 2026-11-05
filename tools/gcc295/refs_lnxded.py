"""Check what matched engine functions refer to, which match_lnxded.py masks.

A function can match retail byte for byte, relocated fields aside, while calling something else or
loading another string. This goes through each matched function's relocations:
- a call or reference to a named function: retail's target must be the function that name is paired
  with, when it's paired;
- a string in .rodata: retail's operand must point at the same text;
- any other symbol: every reference has to agree on one retail address, and different symbols on
  different addresses.

usage:
    python tools/gcc295/refs_lnxded.py [files] [-v]
"""
import argparse
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import match_lnxded as X


def cstring(d, at):
    e = d.find(b"\0", at, at + 400)
    return d[at:e] if e >= 0 else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    retail = X.Retail()
    re_ = retail.e
    t = re_.sec(".text")
    ro = re_.sec(".rodata")
    index = {}
    for g, fs in enumerate(retail.groups):
        for pc, size in fs:
            index.setdefault(size, []).append((pc, g))
    # first pass: pair everything
    units = []
    where = {}
    for src in X.sources():
        rel = os.path.relpath(src, X.SRC).replace("\\", "/")
        obj, errs = X.compile_one(src, X.FLAGS)
        if not obj:
            continue
        funcs = X.object_functions(obj)
        votes = {}
        for name, body, mask in funcs:
            for pc, g in index.get(len(body), []):
                if X.same(body, mask, retail.code(pc, len(body))):
                    votes[g] = votes.get(g, 0) + len(body)
        g = max(votes, key=votes.get) if votes else None
        rows, left = X.pair(funcs, retail, g, X.function_strings(obj))
        base = os.path.splitext(rel)[0].replace("/", "_")
        placed = {r[0]: (r[3],) for r in rows if r[3]}
        asm, obj2 = os.path.join(X.OUT, base + ".s"), os.path.join(X.OUT, base + ".placed.o")
        M.place_like_retail(asm, placed)
        if placed and not M.gas.assemble(asm, obj2):
            obj = obj2
            rows, left = X.pair(X.object_functions(obj2), retail, g, X.function_strings(obj2))
        units.append((rel, obj, rows))
        for r in rows:
            if r[4] == "match":
                where[r[0]] = r[3]
    # Functions identical with relocations masked can pair the wrong way round. If a call says X is at B,
    # where Y is paired, and X and Y have the same bytes, they swap.
    rowsof = {r[0]: (u, k) for u, unit in enumerate(units) for k, r in enumerate(unit[2]) if r[4] == "match"}
    for _ in range(6):
        swaps = 0
        at = {v: k for k, v in where.items()}
        for rel, obj, rows in units:
            e = M.Elf(obj)
            if ".rel.text" not in e.names:
                continue
            text = e.names.index(".text")
            syms = e.symbols(".symtab")
            rels = e.sec(".rel.text")
            ranges = [(val, size, name) for name, val, size, info, shndx in syms if (info & 15) == 2 and shndx == text and size]
            by_name = {r[0]: r for r in rows}
            for i in range(0, rels[5], 8):
                off, info = struct.unpack_from("<II", e.d, rels[4] + i)
                if info & 255 != 2:
                    continue
                owner = next((n for v, s, n in ranges if v <= off < v + s), None)
                r = by_name.get(owner)
                if not r or r[4] != "match":
                    continue
                fstart = next(v for v, s, n in ranges if n == owner)
                field = r[3] + (off - fstart)
                word = struct.unpack_from("<I", re_.d, t[4] + field - t[3])[0]
                target = (field + 4 + word) & 0xffffffff
                x = syms[info >> 8][0]
                if x in where and where[x] != target and target in at:
                    y = at[target]
                    if x in rowsof and y in rowsof:
                        ux, kx = rowsof[x]
                        uy, ky = rowsof[y]
                        rx, ry = units[ux][2][kx], units[uy][2][ky]
                        if len(rx[1]) == len(ry[1]) and X.same(rx[1], rx[2] | ry[2], ry[1]):
                            units[ux][2][kx] = rx[:3] + (ry[3], rx[4])
                            units[uy][2][ky] = ry[:3] + (rx[3], ry[4])
                            where[x], where[y] = ry[3], rx[3]
                            at[where[x]], at[where[y]] = x, y
                            swaps += 1
        if not swaps:
            break
    want = {os.path.relpath(os.path.abspath(f), X.SRC).replace("\\", "/") for f in a.files}
    bad = {}
    sym_addr = {}
    addr_sym = {}
    checked = 0
    for rel, obj, rows in units:
        e = M.Elf(obj)
        if ".rel.text" not in e.names:
            continue
        text = e.names.index(".text")
        sec = e.secs[text]
        syms = e.symbols(".symtab")
        rels = e.sec(".rel.text")
        rd = e.sec(".rodata") if ".rodata" in e.names else None
        rodata_index = e.names.index(".rodata") if rd else -1
        ranges = []
        for name, val, size, info, shndx in syms:
            if (info & 15) == 2 and shndx == text and size:
                ranges.append((val, size, name))
        by_name = {r[0]: r for r in rows}
        for i in range(0, rels[5], 8):
            off, info = struct.unpack_from("<II", e.d, rels[4] + i)
            kind, symi = info & 255, info >> 8
            owner = next((n for v, s, n in ranges if v <= off < v + s), None)
            r = by_name.get(owner)
            if not r or r[4] != "match":
                continue
            fstart = next(v for v, s, n in ranges if n == owner)
            field = r[3] + (off - fstart)
            word = struct.unpack_from("<I", re_.d, t[4] + field - t[3])[0]
            target = (field + 4 + word) & 0xffffffff if kind == 2 else word
            name, val, size, sinfo, shndx = syms[symi]
            add = struct.unpack_from("<i", e.d, sec[4] + off)[0]
            checked += 1
            if not name and shndx == rodata_index and rd:
                ours = cstring(e.d, rd[4] + add + val)
                theirs = cstring(re_.d, ro[4] + target - ro[3]) if ro[3] <= target < ro[3] + ro[5] else None
                if ours and all(32 <= c < 127 or c in (9, 10) for c in ours) and ours != theirs:
                    bad.setdefault(rel + ":" + owner, []).append("string %r, retail %r" % (ours[:40], (theirs or b"")[:40]))
                continue
            if name and (sinfo & 15) == 2 and kind == 2 or (name and shndx == 0 and kind == 2):
                if name in where and where[name] != target:
                    bad.setdefault(rel + ":" + owner, []).append("calls %s (retail %#x), retail's goes to %#x" % (name, where[name], target))
                continue
            if name:
                base = target - add
                old = sym_addr.get(name)
                if old is not None and old != base:
                    bad.setdefault(rel + ":" + owner, []).append("%s at %#x here, %#x elsewhere" % (name, base, old))
                sym_addr.setdefault(name, base)
                other = addr_sym.setdefault(base, name)
                if other != name:
                    bad.setdefault(rel + ":" + owner, []).append("%s and %s are both %#x" % (name, other, base))
    print("%d references checked in %d matched functions" % (checked, len(where)))
    shown = {k: v for k, v in bad.items() if not want or k.split(":")[0] in want}
    print("%d functions refer to something else" % len(shown))
    for k in sorted(shown):
        print("  " + k)
        for x in shown[k][:(99 if a.v else 2)]:
            print("      " + x)


if __name__ == "__main__":
    main()
