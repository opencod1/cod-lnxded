"""Try the orders of a function's local declarations and report which make it match retail cod_lnxded.

Slots and register ties follow declaration order (see docs/porting-notes.md), so when a function differs
only in which slot or register a local gets, the right order can be searched for. Give the file, the
function, and the line numbers (1-based, inclusive) of a block of declarations, one per line; the
lines are permuted in place, each order compiled with match_lnxded.py's analysis, and the file is put
back as it was. A line that declares several names (`int a, b;`) is split into one per name first.

usage:
    python tools/gcc295/permute.py FILE NAME FIRST LAST [--max N] [--keep] [--unit SRC] [--swaps] [--moves]
        --swaps try each pair exchanged instead of every order; --moves each one moved to every other place
        --keep  leave the first matching order in the file
        --unit  the source to compile, when FILE is a header or .inc it includes
"""
import argparse
import itertools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML


def split_decl(line):
    """`\tint a, b;` -> ['\tint a;', '\tint b;'] when it's a plain list of names."""
    m = re.match(r"^(\s*)((?:const\s+|unsigned\s+|signed\s+|struct\s+)*[A-Za-z_]\w*\s*\**)\s*(.+);(\s*)$", line)
    if not m or "(" in m.group(3) or "=" in m.group(3) or "[" in m.group(3):
        return [line]
    ind, typ, names, end = m.groups()
    parts = [p.strip() for p in names.split(",")]
    if len(parts) == 1:
        return [line]
    out = []
    for p in parts:
        stars = re.match(r"^(\**)\s*(\w+)$", p)
        if not stars:
            return [line]
        out.append("%s%s %s%s;%s" % (ind, typ.rstrip(), stars.group(1), stars.group(2), end))
    return out


def status(path, name, retail):
    units = ML.analyse([path], ML.FLAGS, retail, None)
    for u in units:
        for n, b, m, pc, st in u.rows:
            if n == name or n.startswith(name + "__"):
                return st, sum(1 for r in u.rows if r[4] == "match")
    return "gone", 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("file")
    ap.add_argument("name")
    ap.add_argument("first", type=int)
    ap.add_argument("last", type=int)
    ap.add_argument("--max", type=int, default=720)
    ap.add_argument("--keep", action="store_true")
    ap.add_argument("--unit")
    ap.add_argument("--swaps", action="store_true")
    ap.add_argument("--moves", action="store_true")
    a = ap.parse_args()
    path = os.path.abspath(a.file)
    raw = open(path, "rb").read()
    text = raw.decode("latin1")
    nl = "\r\n" if "\r\n" in text else "\n"
    lines = text.split(nl)
    head, block, tail = lines[:a.first - 1], lines[a.first - 1:a.last], lines[a.last:]
    decls = [d for l in block for d in split_decl(l)]
    print("permuting %d declarations:" % len(decls))
    for d in decls:
        print("   " + d.strip())
    retail = ML.Retail()
    unit = os.path.abspath(a.unit) if a.unit else path
    base = status(unit, a.name, retail)
    print("as is: %s (%d in file match)" % base)
    found = None
    try:
        if a.swaps:
            orders = []
            for i, j in itertools.combinations(range(len(decls)), 2):
                p = list(decls)
                p[i], p[j] = p[j], p[i]
                orders.append(p)
        elif a.moves:
            orders = []
            for i in range(len(decls)):
                for j in range(len(decls)):
                    if i != j and j != i + 1:
                        p = list(decls)
                        d = p.pop(i)
                        p.insert(j if j < i else j - 1, d)
                        orders.append(p)
        else:
            orders = itertools.permutations(decls)
        for k, perm in enumerate(orders):
            if k >= a.max:
                break
            open(path, "wb").write(nl.join(head + list(perm) + tail).encode("latin1"))
            st, n = status(unit, a.name, retail)
            if st == "match":
                print("MATCH (%d in file match):" % n)
                for d in perm:
                    print("   " + d.strip())
                found = perm
                if n >= base[1]:
                    break
    finally:
        if found and a.keep:
            open(path, "wb").write(nl.join(head + list(found) + tail).encode("latin1"))
        else:
            open(path, "wb").write(raw)
    if not found:
        print("no order matched")


if __name__ == "__main__":
    main()
