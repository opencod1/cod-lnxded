"""Check where the engine's data symbols sit, against what retail cod_lnxded's code refers to.

match_lnxded.py masks relocations, and data_lnxded.py compares bytes, so neither sees two zero-valued globals swapped
or a global defined in the wrong file. This pairs the engine with retail as match_lnxded.py does. Then, for every
data relocation in a matched function, it reads the address retail's code uses in that place. Each object's
.data/.bss/.rodata should then sit at one fixed distance from retail. A symbol whose retail address doesn't fit its
object's distance is printed. References to another object's data are then checked against that object's distance
(common symbols, which ld places, are skipped).

usage:
    python tools/gcc295/datarefs_lnxded.py [files] [--section .data] [-v]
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
        if sshndx == 0 and sn and externs is not None:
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
    files = [os.path.abspath(a) for a in args] or ML.sources()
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
        # each function as compiled at retail's alignment: the variants' internal padding differs
        variant = {n: (pc % 16 if pc % 16 in u.objs else "nat") for n, pc in matched.items()}
        refs = {}
        ext = {}
        for k in set(variant.values()):
            for fn, lst in data_refs(u.objs[k], {n for n, v in variant.items() if v == k}, ext).items():
                refs[fn] = lst
        for fn, lst in ext.items():
            for off, sym, add in lst:
                if sym in defined:
                    pending.append((u.rel, fn, sym, add, word(matched[fn] + off)))
        per = {}
        for fn, lst in refs.items():
            for off, sec, at, sym in lst:
                if only and sec != only:
                    continue
                per.setdefault(sec, []).append((sym, at, word(matched[fn] + off), fn))
        for sec, lst in sorted(per.items()):
            deltas = Counter(r - at for sym, at, r, fn in lst)
            delta, n = deltas.most_common(1)[0]
            place[(u.rel, sec)] = delta
            wrong = {}
            for sym, at, r, fn in lst:
                if r - at != delta:
                    wrong.setdefault(sym, set()).add((at, r))
            if verbose or wrong:
                print("%-34s %-8s at %#x  (%d references, %d agree)" % (u.rel, sec, delta, len(lst), n))
            for sym, pairs in sorted(wrong.items()):
                bad += 1
                for at, r in sorted(pairs):
                    print("    %-36s ours %#8x  retail %#x (expected %#x)" % (sym, at, r, delta + at))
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
