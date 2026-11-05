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
import re
import subprocess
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


def reorder_asm(asm, address):
    """Rewrite an assembly file with its functions in retail's order, unknown ones last.

    Each function moves with what the compiler put before it, its string constants included,
    so .rodata follows as well. No inlining or register choice changes: only placement."""
    lines = open(asm, encoding="latin1").read().split("\n")
    blocks, cur = [], []
    section = at_start = ".text"
    for l in lines:
        cur.append(l)
        if re.match(r"\s*\.(text|data|bss|section)\b", l):
            section = l
        m = re.match(r"\s*\.size\s+(\S+?),", l)
        if m and m.group(1) in names_in(cur):
            blocks.append((m.group(1), cur, at_start))
            cur = []
            at_start = section
    head = []
    # the file header stays first
    if blocks:
        n, first, start = blocks[0]
        for i, l in enumerate(first):
            if re.match(r"\s*\.(text|data|bss|section)\b", l):
                head, blocks[0] = first[:i], (n, first[i:], start)
                break
    known = sorted((address[n], k) for k, (n, b, s) in enumerate(blocks) if n in address)
    unknown = [k for k, (n, b, s) in enumerate(blocks) if n not in address]
    out = list(head)
    # a block starts in whichever section the one before it ended in: put that back
    for a, k in known:
        out += [blocks[k][2]] + blocks[k][1]
    for k in unknown:
        out += [blocks[k][2]] + blocks[k][1]
    out += [section] + cur
    open(asm, "w", encoding="latin1", newline="\n").write("\n".join(out))


def names_in(block):
    return {l[:-1] for l in block if l.endswith(":") and not l.startswith((".", "\t", " "))}


def laid_out(src, R, flags=M.DEFAULT_FLAGS):
    """Compile SRC with its functions in retail's order; returns the object."""
    base = os.path.splitext(os.path.basename(src))[0] + ".ordered"
    asm = os.path.join(M.OUT, base + ".s")
    obj = os.path.join(M.OUT, base + ".o")
    cmd = [M.GCC] + flags.split() + M.system_includes() + ["-S", src, "-o", asm]
    r = subprocess.run(cmd, stderr=subprocess.PIPE, text=True)
    if r.returncode:
        return None
    reorder_asm(asm, {n: v[0] for n, v in R.items()})
    if M.gas.assemble(asm, obj):
        return None
    return obj


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true", help="list every moved or misplaced function")
    ap.add_argument("--ordered", action="store_true",
                    help="put each file's functions in retail's order in its assembly and compare")
    a = ap.parse_args()
    R = M.retail_funcs()
    if a.ordered:
        return ordered(a, R)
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


def ordered(a, R):
    """Per file: with retail's order, how many functions sit at their retail offset and match?"""
    total = at = same = 0
    print("%-26s %5s %8s %6s" % ("file", "funcs", "at offset", "match"))
    for src in a.files or M.game_sources():
        obj = laid_out(src, R)
        if not obj:
            print("%-26s failed" % os.path.basename(src))
            continue
        F = M.object_funcs(obj)
        layout = [(o, n) for o, n, s, g in object_layout(obj) if n in R and n in F]
        if not layout:
            continue
        # measure from the first function that is in retail's place relative to its neighbours
        o0, n0 = layout[0]
        base = R[n0][0] - o0
        placed = {n for o, n in layout if R[n][0] - base == o}
        good = {n for o, n in layout if M.compare(F[n], R[n]) == "match"}
        total += len(layout)
        at += len(placed)
        same += len(good)
        print("%-26s %5d %8d %6d" % (os.path.basename(src), len(layout), len(placed), len(good)))
        if a.v:
            for o, n in layout:
                if n not in placed or n not in good:
                    print("    %-40s ours %#x retail %#x %s" % (n, o + base, R[n][0], "" if n in good else "differs"))
    print("\n%d functions, %d at their retail offset, %d match" % (total, at, same))


if __name__ == "__main__":
    main()
