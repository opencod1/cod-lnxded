"""Retail's definition order for one engine file, read from where each function's strings sit in its .rodata.

GCC 2.95 writes a function's string literals when it compiles the function, deferred or not, so an object's
.rodata strings are in the order its functions were defined. For each of our functions that loads a string,
this finds that string in retail's .rodata and prints the functions in that order, beside ours; a function
whose place differs is marked. Functions without strings can't be placed this way.

usage:
    python tools/gcc295/strorder_lnxded.py FILE [--range LO HI]   (search retail's .rodata only in [LO, HI))
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML
import match as M
import order as O


def main():
    path = os.path.abspath(sys.argv[1])
    retail = ML.Retail()
    sec = retail.e.sec(".rodata")
    hay = retail.e.d[sec[4]:sec[4] + sec[5]]
    if "--range" in sys.argv:
        i = sys.argv.index("--range")
        lo, hi = int(sys.argv[i + 1], 16) - sec[3], int(sys.argv[i + 2], 16) - sec[3]
        hay = b"\xff" * lo + hay[lo:hi]
    units = ML.analyse([path], ML.FLAGS, retail, None)
    u = units[0]
    obj = os.path.join(ML.OUT, os.path.splitext(u.rel)[0].replace("/", "_") + ".o")
    strs = ML.function_strings(obj)
    # our definition order: the order the strings come in our .rodata
    e = M.Elf(obj)
    ours_ro = e.d[e.sec(".rodata")[4]:e.sec(".rodata")[4] + e.sec(".rodata")[5]]
    rows = []
    for name, lst in strs.items():
        texts = sorted(set(t for off, t in lst), key=lambda t: ours_ro.find(t + b"\0"))
        mine = min(ours_ro.find(t + b"\0") for t in texts)
        theirs = [hay.find(b"\0" + t + b"\0") for t in texts if len(t) >= 3]
        theirs = [k for k in theirs if k >= 0]
        rows.append((min(theirs) if theirs else None, mine, name, texts[0][:40]))
    placed = sorted((r for r in rows if r[0] is not None), key=lambda r: r[0])
    by_ours = [r[2] for r in sorted(placed, key=lambda r: r[1])]
    lis = set(i for i, _ in ML.longest_increasing([(i, r[0]) for i, r in
                                                    enumerate(sorted(placed, key=lambda r: r[1]))]))
    moved = {by_ours[i] for i in range(len(by_ours)) if i not in lis}
    print("retail's order (by strings):")
    for at, mine, name, text in placed:
        print("  %s %#8x  %-40s %r" % ("*" if name in moved else " ", sec[3] + at, name, text))
    for at, mine, name, text in rows:
        if at is None:
            print("    not in retail's .rodata: %-30s %r" % (name, text))


if __name__ == "__main__":
    main()
