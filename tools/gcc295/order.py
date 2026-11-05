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

    GCC writes a function's strings when it expands the function, but its constant pool and code
    when it writes the function out, which for an inline candidate is much later. So the pool moves
    with the function, and everything else stays with the next function that doesn't move. No
    inlining or register choice changes: only placement."""
    lines = open(asm, encoding="latin1").read().split("\n")
    blocks, cur = [], []
    section = at_start = ".text"
    for l in lines:
        cur.append(l)
        if SECTION.match(l):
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
            if SECTION.match(l):
                head, blocks[0] = first[:i], (n, first[i:], start)
                break
    parts = [split_block(n, b, start) for n, b, start in blocks]
    known = sorted((address[n], k) for k, (n, b, st) in enumerate(blocks) if n in address)
    unknown = [k for k, (n, b, st) in enumerate(blocks) if n not in address]
    natural = [k for k, (n, b, st) in enumerate(blocks) if n in address]
    stay = {natural[i] for i in range(len(natural))} - {natural[i] for i in moved_functions([address[blocks[k][0]] for k in natural])}
    # what was written before a function that moves goes with the next one that doesn't
    attached = {}
    pending = []
    for k in range(len(blocks)):
        pending += parts[k][0]
        if blocks[k][0] not in address:
            # data has its place in the stream; only a function we can't place goes last
            if is_function(blocks[k][1], blocks[k][0]):
                continue
            pending += parts[k][1] + parts[k][2]
        if k in stay:
            attached[k] = pending
            pending = []
    out = list(head)
    for a, k in known:
        out += attached.get(k, []) + parts[k][1] + parts[k][2]
    out += pending
    for k in unknown:
        if is_function(blocks[k][1], blocks[k][0]):
            out += parts[k][1] + parts[k][2]
    out += [section] + cur
    open(asm, "w", encoding="latin1", newline="\n").write("\n".join(out))


def is_function(block, name):
    return any(re.match(r"\s*\.type\s+%s,\s*@function" % re.escape(name), l) for l in block)


SECTION = re.compile(r"\s*\.(text|data|bss|section)\b")


def split_block(name, block, start):
    """(written at expansion, constant pool, function) of one block of assembly."""
    at = next(i for i, l in enumerate(block) if l == name + ":")
    # the function's .align, .globl and .type come just before its label
    while at and not SECTION.match(block[at - 1]) and not block[at - 1].startswith(".LC") and not re.match(r"\s*\.(long|byte|value|string|ascii)", block[at - 1]):
        at -= 1
    before, function = block[:at], block[at:]
    early, pool = [start], []
    i = 0
    section = start
    while i < len(before):
        l = before[i]
        if SECTION.match(l):
            section = l
            early.append(l)
            i += 1
            continue
        # a constant: its alignment, its label and its data
        k = i
        while k < len(before) and re.match(r"\s*\.(align|p2align)\b", before[k]):
            k += 1
        if k < len(before) and re.match(r"\.LC\d+:$", before[k]):
            e = k + 1
            while e < len(before) and re.match(r"\s*\.(long|byte|value)\b", before[e]):
                e += 1
            if e > k + 1 and (e >= len(before) or not re.match(r"\s*\.(string|ascii)\b", before[e])):
                pool += [section] + before[i:e]
                i = e
                continue
        early.append(l)
        i += 1
    return early + [section], pool, [section] + function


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
