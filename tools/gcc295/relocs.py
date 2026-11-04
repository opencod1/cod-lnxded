"""Check what matching functions refer to, which match.py's masked comparison cannot see.

match.py masks relocated fields, so a function calling the wrong symbol still counts as a match.
Retail game.mp.i386.so was linked without -fPIC, so its REL sections have an entry for each reference
to an exported symbol. This compares those with our objects' relocations, function by function.

usage:
    python tools/gcc295/relocs.py [files...] [-v]
"""
import argparse
import collections
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M

R_386_32, R_386_PC32, R_386_RELATIVE = 1, 2, 8


def retail_relocs():
    """{address: (type, symbol name)} from .rel.dyn; RELATIVE entries have no name."""
    e = M.Elf(M.RETAIL)
    out = {}
    dyn = e.symbols(".dynsym")
    for rel in e.secs:
        if rel[1] != 9:  # SHT_REL
            continue
        for k in range(0, rel[5], 8):
            off, info = struct.unpack_from("<II", e.d, rel[4] + k)
            t, s = info & 255, info >> 8
            out[off] = (t, dyn[s][0] if s else None)
    return out


def object_relocs(path):
    """[(offset, type, symbol name, is_section_symbol)] for .rel.text."""
    e = M.Elf(path)
    if ".rel.text" not in e.names:
        return []
    rel = e.sec(".rel.text")
    syms = e.symbols(".symtab")
    out = []
    for k in range(0, rel[5], 8):
        off, info = struct.unpack_from("<II", e.d, rel[4] + k)
        name, val, size, sinfo, shndx = syms[info >> 8]
        section = (sinfo & 15) == 3
        local = (sinfo >> 4) == 0
        out.append((off, info & 255, name, section or local))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true", help="list every differing reference")
    a = ap.parse_args()
    R = M.retail_funcs()
    RR = retail_relocs()
    wrong = collections.Counter()
    where = collections.defaultdict(list)
    checked = same = local_ok = 0
    for src in a.files or M.game_sources():
        obj = M.compile_one(src, M.DEFAULT_FLAGS, False, None, ".whole")
        if not obj:
            continue
        e = M.Elf(obj)
        funcs = sorted((v, n, s) for n, v, s, i, sh in e.symbols(".symtab")
                       if (i & 15) == 2 and s and n in R and len(R[n][1]) == s)
        relocs = object_relocs(obj)
        for v, n, s in funcs:
            for off, t, name, is_local in relocs:
                if not v <= off < v + s:
                    continue
                addr = R[n][0] + off - v
                retail = RR.get(addr)
                checked += 1
                if is_local:
                    # ours is local to the file: retail must not name an exported symbol
                    if retail and retail[1]:
                        wrong[(name or "(section)", retail[1])] += 1
                        where[(name or "(section)", retail[1])].append(n)
                    else:
                        local_ok += 1
                elif retail and retail[1] == name:
                    same += 1
                else:
                    other = retail[1] if retail and retail[1] else "(local in retail)"
                    wrong[(name, other)] += 1
                    where[(name, other)].append(n)
    print("%d references: %d same symbol, %d local in both, %d differ"
          % (checked, same, local_ok, sum(wrong.values())))
    for (ours, theirs), c in wrong.most_common():
        print("%5d  ours %-34s retail %-34s %s" % (c, ours, theirs, " ".join(sorted(set(where[(ours, theirs)]))[:4]) if a.v else ""))


if __name__ == "__main__":
    main()
