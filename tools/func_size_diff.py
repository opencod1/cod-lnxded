"""
func_size_diff.py -- compare function sizes in our game module with retail's.

Retail game.mp.i386.so is stripped but its .dynsym still names and sizes every
global function.  Ours (built with symbols) has the same names where the code
is shared.  Different compilers produce different sizes, so only large ratios
mean something: a function far smaller or larger than retail's usually has
different logic, a different inlining shape, or a body that moved.

usage:
    python tools/func_size_diff.py [ours.so] [retail.so] [--all] [--min-ratio R]
"""
import os
import struct
import sys

DEFAULT_OURS = "build/main/game.mp.i386.so"
DEFAULT_RETAIL = os.path.join(os.environ.get("COD1_RETAIL_DIR") or os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "CoD1symbols", "1.1", "Linux"), "game.mp.i386.so")


def func_symbols(path):
    d = open(path, "rb").read()
    shoff = struct.unpack_from("<I", d, 32)[0]
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 46)
    secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]
    names = secs[shstrndx]

    def nm(base, off):
        return d[base + off:d.index(b"\0", base + off)].decode()

    by = {nm(names[4], s[0]): s for s in secs}
    out = {}
    for tab, strtab in ((".symtab", ".strtab"), (".dynsym", ".dynstr")):
        if tab not in by:
            continue
        st, ss = by[tab], by[strtab]
        for i in range(0, st[5], 16):
            name, val, size, info, other, shndx = struct.unpack_from("<IIIBBH", d, st[4] + i)
            # functions with global or weak binding: what a .so exports
            if (info & 15) == 2 and (info >> 4) in (1, 2) and shndx and size:
                out.setdefault(nm(ss[4], name), size)
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    ours = args[0] if args else DEFAULT_OURS
    retail = args[1] if len(args) > 1 else DEFAULT_RETAIL
    min_ratio = 1.6
    if "--min-ratio" in sys.argv:
        min_ratio = float(sys.argv[sys.argv.index("--min-ratio") + 1])

    O, R = func_symbols(ours), func_symbols(retail)
    common = sorted(set(O) & set(R))
    rows = []
    for n in common:
        r, o = R[n], O[n]
        ratio = max(r, o) / max(min(r, o), 1)
        rows.append((ratio, n, r, o))
    rows.sort(reverse=True)

    flagged = [x for x in rows if x[0] >= min_ratio and max(x[2], x[3]) >= 64]
    shown = rows if "--all" in sys.argv else flagged
    print(f"{'ratio':>6} {'retail':>7} {'ours':>7}  function")
    for ratio, n, r, o in shown:
        print(f"{ratio:6.2f} {r:7d} {o:7d}  {n}")
    tr, to = sum(R[n] for n in common), sum(O[n] for n in common)
    print(f"\n{len(common)} shared functions; {len(flagged)} differ by >= {min_ratio}x "
          f"(and >= 64 bytes); total size retail {tr} / ours {to}")
    print(f"retail-only: {len(set(R) - set(O))}  ours-only: {len(set(O) - set(R))}")


if __name__ == "__main__":
    main()
