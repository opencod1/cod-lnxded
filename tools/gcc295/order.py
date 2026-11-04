"""Compare each game source file's function layout with retail game.mp.i386.so.

Compiles every file as the compiler lays it out (no per-function placement) and reports, per
file, where its global functions sit in retail: whether the file's range in retail is contiguous,
which functions are out of order, and how far each one is from its retail offset. It reads what
the object says, so it also shows functions that live in the wrong file.

usage:
    python tools/gcc295/order.py [files...] [-v]
"""
import argparse
import bisect
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M


def object_layout(path):
    """[(offset, name, size, is_global)] for the functions in .text, by offset."""
    e = M.Elf(path)
    text = e.names.index(".text")
    out = []
    for name, val, size, info, shndx in e.symbols(".symtab"):
        if (info & 15) == 2 and size and 0 < shndx < len(e.secs):
            if shndx == text:
                out.append((val, name, size, (info >> 4) == 1))
    return sorted(out)


def moved_functions(addresses):
    """Indexes outside a longest increasing run of ADDRESSES: the fewest functions to move."""
    tails, tail_index, prev = [], [], [-1] * len(addresses)
    for i, a in enumerate(addresses):
        k = bisect.bisect_left(tails, a)
        if k:
            prev[i] = tail_index[k - 1]
        if k == len(tails):
            tails.append(a)
            tail_index.append(i)
        else:
            tails[k] = a
            tail_index[k] = i
    keep = set()
    i = tail_index[-1] if tail_index else -1
    while i >= 0:
        keep.add(i)
        i = prev[i]
    return [i for i in range(len(addresses)) if i not in keep]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true", help="list every moved or misplaced function")
    a = ap.parse_args()
    R = M.retail_funcs()
    files = a.files or M.game_sources()
    placed = {}
    units = []
    for src in files:
        obj = M.compile_one(src, M.DEFAULT_FLAGS, False, None, ".whole")
        if not obj:
            continue
        layout = object_layout(obj)
        glob = [(o, n, s) for o, n, s, g in layout if g and n in R]
        extra = [n for o, n, s, g in layout if g and n not in R]
        statics = [(o, n, s) for o, n, s, g in layout if not g]
        for o, n, s in glob:
            placed[n] = os.path.basename(src)
        units.append((src, glob, extra, statics))

    # link order: files by where most of their functions sit in retail
    def middle(u):
        addrs = sorted(R[n][0] for o, n, s in u[1])
        return addrs[len(addrs) // 2] if addrs else 0
    units = [u for u in sorted(units, key=middle)]
    allr = sorted((v[0], len(v[1]), n) for n, v in R.items())
    home = {}
    for u in units:
        for o, n, s in u[1]:
            home[n] = os.path.basename(u[0])

    total_moved = total_off = total = 0
    print("%-22s %5s %6s %6s %7s  %s" % ("file", "funcs", "moved", "offset", "static", "retail range"))
    for src, glob, extra, statics in units:
        base = os.path.basename(src)
        if not glob:
            continue
        addrs = [R[n][0] for o, n, s in glob]
        moved = moved_functions(addrs)
        lo, hi = min(addrs), max(addrs)
        # the file's start in retail: its lowest function, less its offset in our object
        first = min(range(len(glob)), key=lambda i: addrs[i])
        base_addr = addrs[first] - glob[first][0]
        off = sum(1 for (o, n, s), r in zip(glob, addrs) if r - base_addr != o)
        total += len(glob)
        total_moved += len(moved)
        total_off += off
        print("%-22s %5d %6d %6d %7d  %#x-%#x" % (base, len(glob), len(moved), off, len(statics), lo, hi))
        strangers = [n for v, l, n in allr if lo <= v <= hi and home.get(n) != base]
        if a.v:
            for i in moved:
                print("    moved   %-40s retail %#x" % (glob[i][1], addrs[i]))
            for n in strangers:
                print("    between %-40s retail %#x, ours in %s" % (n, R[n][0], home.get(n, "no file")))
            for n in extra:
                print("    not exported in retail: %s" % n)
        else:
            if strangers:
                print("    %d retail functions from elsewhere inside its range" % len(strangers))
            if extra:
                print("    %d globals retail does not export" % len(extra))
    missing = sorted(n for n in R if n not in home)
    print("\n%d functions, %d out of order, %d not at their retail offset" % (total, total_moved, total_off))
    print("%d retail functions in no file here%s" % (len(missing), (": " + " ".join(missing[:40])) if missing else ""))


if __name__ == "__main__":
    main()
