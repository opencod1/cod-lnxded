"""Check where the engine's data symbols sit, against what retail cod_lnxded's code refers to.

match_lnxded.py masks relocations, and data_lnxded.py compares bytes, so neither sees two zero-valued globals swapped
or a global defined in the wrong file. This pairs the engine with retail as match_lnxded.py does. Then, for every
data relocation in a matched function, it reads the address retail's code uses in that place. Each object's
.data/.bss/.rodata should then sit at one fixed distance from retail. A symbol whose retail address doesn't fit its
object's distance is printed. References to another object's data are then checked against that object's distance
(common symbols, which ld places, are skipped).

usage:
    python tools/gcc295/datarefs_lnxded.py [files] [--section .data] [-v]
    python tools/gcc295/datarefs_lnxded.py [files] --at LO HI    (name our symbol for each retail address in [LO, HI))
    python tools/gcc295/datarefs_lnxded.py [files] --layout [--section .bss]   (each object's symbols in retail's order)
"""
import os
import struct
import sys
from collections import Counter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import match_lnxded as ML

R_386_32 = 1


def data_refs(path, funcs, externs=None):
    """{function: [(offset in the function, section name, offset in that section, symbol name)]} for the absolute
    relocations of the named functions that resolve to data defined in this object. Those to undefined symbols go
    in externs, {function: [(offset in the function, symbol name, addend)]}, when it is given."""
    e = M.Elf(path)
    syms = e.symbols(".symtab")
    names = {}
    for n, v, size, info, shndx in syms:
        if n and 0 < shndx < len(e.secs) and (info & 15) in (0, 1):
            names.setdefault((shndx, v), n)
    out = {}
    text = e.names.index(".text")
    if ".rel.text" not in e.names:
        return out
    code = e.secs[text]
    rel = e.sec(".rel.text")
    starts = [(v, size, n) for n, v, size, info, shndx in syms if (info & 15) == 2 and shndx == text and size and n in funcs]
    for i in range(0, rel[5], 8):
        off, info = struct.unpack_from("<II", e.d, rel[4] + i)
        if info & 255 != R_386_32:
            continue
        sn, sv, ssz, sinfo, sshndx = syms[info >> 8]
        if sshndx in (0, 0xfff2) and sn and externs is not None:   # undefined, or common (ld places it)
            add = struct.unpack_from("<i", e.d, code[4] + off)[0]
            for v, size, n in starts:
                if v <= off < v + size:
                    externs.setdefault(n, []).append((off - v, sn, add))
                    break
            continue
        if not 0 < sshndx < len(e.secs):
            continue
        sec = e.names[sshndx]
        if not (sec in (".data", ".bss", ".rodata") or sec.startswith(".rodata")):
            continue
        add = struct.unpack_from("<i", e.d, code[4] + off)[0]
        at = (sv if sinfo & 15 != 3 else 0) + add
        for v, size, n in starts:
            if v <= off < v + size:
                out.setdefault(n, []).append((off - v, sec, at, names.get((sshndx, at)) or sn or "%s+%#x" % (sec, at)))
                break
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("-")]
    verbose = "-v" in sys.argv
    only = None
    if "--section" in sys.argv:
        only = sys.argv[sys.argv.index("--section") + 1]
        args = [a for a in args if a != only]
    at_range = None
    if "--at" in sys.argv:
        i = sys.argv.index("--at")
        at_range = (int(sys.argv[i + 1], 16), int(sys.argv[i + 2], 16))
        args = [a for a in args if a not in sys.argv[i + 1:i + 3]]
    files = [os.path.abspath(a) for a in args] or ML.sources()
    seen = {}       # retail address: {(symbol, its object, section, offset in the symbol)}
    retail = ML.Retail()
    word = lambda a: struct.unpack_from("<I", retail.e.d, retail.e.sec(".text")[4] + a - retail.e.sec(".text")[3])[0]
    units = ML.analyse(files, ML.FLAGS, retail, None)
    bad = 0
    defined = {}     # symbol: (unit, section, offset)
    place = {}       # (unit, section): retail address of the section's start
    pending = []     # (unit, function, symbol, offset in the symbol, retail address)
    for u in units:
        e = M.Elf(u.objs[0])
        for n, v, size, info, shndx in e.symbols(".symtab"):
            if n and info >> 4 == 1 and (info & 15) == 1 and 0 < shndx < len(e.secs):
                defined[n] = (u.rel, e.names[shndx], v)
    for u in units:
        matched = {name: pc for name, body, mask, pc, state in u.rows if state == "match"}
        # each function from the variant that matched: the variants' internal padding differs
        bodies = {name: body for name, body, mask, pc, state in u.rows if state == "match"}
        variant = {n: next((k for k in u.objs if u.funcs[k].get(n, (None,))[0] == bodies[n]), 0) for n in matched}
        refs = {}
        ext = {}
        for k in set(variant.values()):
            for fn, lst in data_refs(u.objs[k], {n for n, v in variant.items() if v == k}, ext).items():
                refs[fn] = lst
        for fn, lst in ext.items():
            for off, sym, add in lst:
                r = word(matched[fn] + off)
                if sym in defined:
                    pending.append((u.rel, fn, sym, add, r))
                owner = defined.get(sym, ("common", "", 0))
                seen.setdefault(r - add, set()).add((sym, owner[0] + (" " + owner[1] if owner[1] else ""), add))
        per = {}
        for fn, lst in refs.items():
            for off, sec, at, sym in lst:
                if only and sec != only:
                    continue
                r = word(matched[fn] + off)
                per.setdefault(sec, []).append((sym, at, r, fn))
                seen.setdefault(r, set()).add((sym, u.rel + " " + sec, 0))
        for sec, lst in sorted(per.items()):
            deltas = Counter(r - at for sym, at, r, fn in lst)
            delta, n = deltas.most_common(1)[0]
            place[(u.rel, sec)] = delta
            wrong = {}
            for sym, at, r, fn in lst:
                if r - at != delta:
                    wrong.setdefault(sym, set()).add((at, r))
            if "--layout" in sys.argv:
                sizes = {}
                e = M.Elf(u.objs[0])
                for n, v, size, info, shndx in e.symbols(".symtab"):
                    if 0 < shndx < len(e.secs) and e.names[shndx] == sec and size:
                        sizes[v] = (n, size)
                first = {}
                for sym, at, r, fn in lst:
                    if at in sizes:
                        first.setdefault(at, r - at + at)
                print("%s %s" % (u.rel, sec))
                prev = None
                for at, r in sorted(first.items(), key=lambda x: x[1]):
                    sname, size = sizes[at]
                    gap = "" if prev is None else "%+d" % (r - prev)
                    print("    %#10x  %-40s ours %#8x  size %#7x  %s" % (r, sname, at, size, gap))
                    prev = r + size
            if verbose or wrong:
                print("%-34s %-8s at %#x  (%d references, %d agree)" % (u.rel, sec, delta, len(lst), n))
            for sym, pairs in sorted(wrong.items()):
                bad += 1
                for at, r in sorted(pairs):
                    print("    %-36s ours %#8x  retail %#x (expected %#x)" % (sym, at, r, delta + at))
    if at_range:
        for r in sorted(a for a in seen if at_range[0] <= a < at_range[1]):
            print("%#x  %s" % (r, ", ".join(sorted("%s (%s%s)" % (sym, rel, " +%d" % add if add else "")
                                                     for sym, rel, add in seen[r]))))
        return
    away = {}
    for rel, fn, sym, add, r in pending:
        owner, sec, v = defined[sym]
        if (only and sec != only) or (owner, sec) not in place:
            continue
        if r != place[(owner, sec)] + v + add:
            away.setdefault((owner, sec, sym), set()).add((rel, fn, r - add, place[(owner, sec)] + v))
    if away:
        print("references from other objects:")
    for (owner, sec, sym), lst in sorted(away.items()):
        bad += 1
        print("    %-36s %s %s: expected %#x" % (sym, owner, sec, sorted(lst)[0][3]))
        for rel, fn, r, exp in sorted(lst)[:3]:
            print("        %s:%s uses %#x" % (rel, fn, r))
    print("%d symbols away from their object's place" % bad)


if __name__ == "__main__":
    main()
