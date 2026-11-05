"""Compile game-module sources with GCC 2.95.2 and compare each function's bytes with retail.

Retail game.mp.i386.so is stripped, but its .dynsym gives every global function's address
and size. Each source file is compiled to assembly with toolchain/gcc295 and assembled
with zig (clang's assembler); every global function in the object is then compared with
retail's bytes. Relocated fields in our object (4 bytes each) are masked: retail holds
link-time values there.

usage:
    python tools/gcc295/match.py [files...] [--flags "..."] [-v] [--diff NAME] [--save]
    files default to the game module's sources (CMakeLists.txt's game target).
    tools/gcc295/matching.txt lists the functions that match; a run reports any it lost
    (and exits 1), and --save after a full run records the new set.

Each function is compared at its retail address mod 16 (place_like_retail). That placement
can change how gas relaxes a jump near the short range, so a file with mismatches is also
assembled with its functions in retail's order (order.py), and a function matching there counts.
"""
import argparse
import os
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import importlib
gas = importlib.import_module("as")

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
GCC = os.path.join(REPO, "toolchain", "gcc295", "bin", "i686-pc-linux-gnu-gcc.exe")
RETAIL = r"E:\2026\CoD1symbols\1.1\Linux\game.mp.i386.so"
OUT = os.path.join(REPO, "build-gcc295")
# functions known to match; a run that loses one reports it and exits 1
BASELINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "matching.txt")
# static functions have no symbols in retail: statics_map.py says where they are
STATICS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "statics_map.txt")
# Retail's flags as far as the code shows: -O3 (small functions inlined), frame pointer kept,
# IEEE float compares (no -ffast-math; the inline fsqrt is glibc 2.1's <bits/mathinline.h>),
# default -mcpu=pentiumpro of an i686-pc-linux-gnu compiler.
DEFAULT_FLAGS = "-O3 -DNDEBUG -DGAMEDLL -fexceptions"


def system_includes():
    """glibc 2.1.3 headers are in the compiler's default path (tools/gcc295/glibc_headers.py)."""
    inc = os.path.join(REPO, "toolchain", "gcc295", "i686-pc-linux-gnu", "include", "features.h")
    if not os.path.isfile(inc):
        raise SystemExit("run tools/gcc295/glibc_headers.py first")
    return []


class Elf:
    def __init__(self, path):
        self.d = d = open(path, "rb").read()
        shoff = struct.unpack_from("<I", d, 32)[0]
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 46)
        self.secs = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]
        self.names = [self.str(self.secs[shstrndx][4], s[0]) for s in self.secs]

    def str(self, base, off):
        return self.d[base + off:self.d.index(b"\0", base + off)].decode()

    def sec(self, name):
        return self.secs[self.names.index(name)]

    def symbols(self, tab):
        st = self.sec(tab)
        ss = self.secs[st[6]]
        out = []
        for i in range(0, st[5], 16):
            name, val, size, info, other, shndx = struct.unpack_from("<IIIBBH", self.d, st[4] + i)
            out.append((self.str(ss[4], name), val, size, info, shndx))
        return out


def statics_map():
    """{(source file stem, name): (retail address, size with padding)} from statics_map.py."""
    out = {}
    if os.path.isfile(STATICS):
        for line in open(STATICS):
            base, name, addr, size = line.split()
            out[(os.path.splitext(base)[0], name)] = (int(addr, 16), int(size))
    return out


def trim_padding(b):
    """A static's size isn't recorded: it ends at the last ret with only padding after it."""
    pads = (b"\x90", b"\x89\xf6", b"\x8d\x76\x00", b"\x8d\x74\x26\x00",
            b"\x8d\xb6\x00\x00\x00\x00", b"\x8d\xb4\x26\x00\x00\x00\x00")
    def padding(x):
        while x:
            for p in pads:
                if x.startswith(p):
                    x = x[len(p):]
                    break
            else:
                return False
        return True
    for i in range(len(b) - 1, -1, -1):
        if b[i] == 0xC3 and padding(b[i + 1:]):
            return b[:i + 1]
    return b


def retail_funcs(exported_only=False):
    e = Elf(RETAIL)
    text = e.sec(".text")
    out = {}
    for name, val, size, info, shndx in e.symbols(".dynsym"):
        if (info & 15) == 2 and shndx and size:
            off = val - text[3] + text[4]
            out[name] = (val, e.d[off:off + size])
    if not exported_only:
        for (base, name), (val, size) in statics_map().items():
            off = val - text[3] + text[4]
            out.setdefault(name, (val, trim_padding(e.d[off:off + size])))
    return out


def local_call_fields(code):
    """Offsets of rel32 fields in calls that leave the function without a relocation:
    calls to static functions in the same file, whose distance depends on layout."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    out = set()
    for i in md.disasm(code, 0):
        if i.bytes[0] == 0xE8 and i.size == 5:
            target = (i.address + 5 + int.from_bytes(i.bytes[1:5], "little", signed=True)) & 0xFFFFFFFF
            if not 0 <= target < len(code):
                out.update(range(i.address + 1, i.address + 5))
    return out


def object_funcs(path):
    """{name: (bytes, set of masked offsets)} for global functions in a relocatable ELF."""
    e = Elf(path)
    relocs = {}
    for i, s in enumerate(e.secs):
        if s[1] == 9:  # SHT_REL
            target = s[7]
            for k in range(0, s[5], 8):
                off, info = struct.unpack_from("<II", e.d, s[4] + k)
                relocs.setdefault(target, set()).update(range(off, off + 4))
    out = {}
    stem = os.path.basename(path).split(".")[0]
    mapped = {n for b, n in statics_map() if b == stem}
    for name, val, size, info, shndx in e.symbols(".symtab"):
        if (info & 15) == 2 and ((info >> 4) in (1, 2) or name in mapped) and size and 0 < shndx < len(e.secs):
            s = e.secs[shndx]
            b = e.d[s[4] + val:s[4] + val + size]
            mask = {o - val for o in relocs.get(shndx, ()) if val <= o < val + size}
            mask |= local_call_fields(b)
            out[name] = (b, mask)
    return out


def place_like_retail(asm, retail):
    """Start each global function at its retail address mod 16.

    Functions are only 4-byte aligned (.align 4) but loops are aligned with .p2align 4,,7,
    so a function's padding depends on where the functions before it in the file end.
    Placing each one at its retail offset compares it on its own, before the rest of its
    file matches."""
    text = open(asm, encoding="latin1").read()
    out = []
    for line in text.splitlines():
        name = line[:-1] if line.endswith(":") and not line.startswith((".", "\t", " ")) else None
        if name in retail:
            out.append("\t.p2align 4,0x90")
            k = retail[name][0] % 16
            if k:
                out.append("\t.skip %d,0x90" % k)
        out.append(line)
    open(asm, "w", encoding="latin1", newline="\n").write("\n".join(out) + "\n")


def compile_one(src, flags, verbose, retail=None, tag=""):
    base = os.path.splitext(os.path.basename(src))[0] + tag
    os.makedirs(OUT, exist_ok=True)
    asm = os.path.join(OUT, base + ".s")
    obj = os.path.join(OUT, base + ".o")
    cmd = [GCC] + flags.split() + system_includes() + ["-S", src, "-o", asm]
    r = subprocess.run(cmd, stderr=subprocess.PIPE, text=True)
    errs = [l for l in r.stderr.splitlines() if "warning:" not in l and "In file included" not in l
            and not l.strip().startswith("from ")]
    if r.returncode != 0:
        sys.stderr.write("gcc failed: %s\n%s\n" % (src, "\n".join(errs[:20])))
        return None
    if retail:
        place_like_retail(asm, retail)
    if gas.assemble(asm, obj):
        sys.stderr.write("assembler failed: %s\n" % src)
        return None
    return obj


def compile_ordered(src, flags, retail):
    """The real layout: the file's functions in retail's order, nothing else moved."""
    import order
    return order.laid_out(src, retail, flags)


def compare(ours, theirs):
    b, mask = ours
    r = theirs[1]
    if len(b) != len(r):
        return "size"
    same = all(b[i] == r[i] or i in mask for i in range(len(b)))
    return "match" if same else "differs"


def show_diff(name, ours, theirs):
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.syntax = capstone.CS_OPT_SYNTAX_ATT
    mask = ours[1]
    ia, ib = list(md.disasm(ours[0], 0)), list(md.disasm(theirs[1], 0))
    fmt = lambda i: "%-22s %s %s" % (i.bytes.hex(), i.mnemonic, i.op_str)

    def same(x, y):
        # equal bytes, ignoring our relocated fields (retail holds link-time values there)
        return (x.address == y.address and x.size == y.size and
                all(x.bytes[k] == y.bytes[k] or x.address + k in mask for k in range(x.size)))

    print("== %s: ours %d bytes, retail %d bytes" % (name, len(ours[0]), len(theirs[1])))
    for k in range(max(len(ia), len(ib))):
        x = ia[k] if k < len(ia) else None
        y = ib[k] if k < len(ib) else None
        mark = " " if x and y and same(x, y) else "*"
        print("%s %4x %-50s | %s" % (mark, (x or y).address, fmt(x)[:50] if x else "", fmt(y)[:50] if y else ""))


def game_sources():
    import glob
    srcs = sorted(glob.glob(os.path.join(REPO, "src", "game_mp", "*.c")))
    srcs += [os.path.join(REPO, "src", "universal", f) for f in
             ("com_math.c", "q_shared.c", "q_parse.c")]
    return srcs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("--flags", default=DEFAULT_FLAGS)
    ap.add_argument("-v", action="store_true", help="list every function")
    ap.add_argument("--save", action="store_true",
                    help="record the matching functions in tools/gcc295/matching.txt")
    ap.add_argument("--as-is", action="store_true",
                    help="keep the compiler's placement instead of retail's address mod 16")
    ap.add_argument("--diff", action="append", default=[], help="disassemble NAME side by side")
    a = ap.parse_args()
    files = a.files or game_sources()
    R = retail_funcs()
    totals = {"match": 0, "differs": 0, "size": 0, "missing": 0}
    matched, compared = set(), set()
    nbytes = [0, 0]
    for src in files:
        obj = compile_one(src, a.flags, a.v, None if a.as_is else R)
        if not obj:
            continue
        O = object_funcs(obj)
        res = {n: compare(f, R[n]) for n, f in O.items() if n in R}
        if not a.as_is and any(v != "match" for v in res.values()):
            whole = compile_ordered(src, a.flags, R)
            if whole:
                for n, f in object_funcs(whole).items():
                    if res.get(n, "match") != "match" and compare(f, R[n]) == "match":
                        res[n] = "match"
                        O[n] = f
        for n, f in O.items():
            if n not in R:
                continue
            totals[res[n]] += 1
            nbytes[1] += len(R[n][1])
            if res[n] == "match":
                nbytes[0] += len(R[n][1])
            if n in a.diff:
                show_diff(n, f, R[n])
        m = sum(1 for v in res.values() if v == "match")
        print("%-28s %4d/%-4d match" % (os.path.basename(src), m, len(res)))
        if a.v:
            for n in sorted(res):
                print("    %-8s %s (ours %d, retail %d)" % (res[n], n, len(O[n][0]), len(R[n][1])))
        matched.update(n for n, v in res.items() if v == "match")
        compared.update(res)
    t = sum(totals[k] for k in ("match", "differs", "size"))
    print("\nfunctions: %d match, %d same size but differ, %d different size (of %d)"
          % (totals["match"], totals["differs"], totals["size"], t))
    if nbytes[1]:
        print("bytes in matching functions: %d / %d (%.1f%%)" % (nbytes[0], nbytes[1], 100.0 * nbytes[0] / nbytes[1]))

    # regressions against the committed list of matching functions
    base = set(open(BASELINE).read().split()) if os.path.isfile(BASELINE) else set()
    lost = sorted((base & compared) - matched)
    if lost:
        print("\nREGRESSED (matched before): " + " ".join(lost))
    if a.save:
        if a.files:
            raise SystemExit("--save needs a full run (no file arguments)")
        open(BASELINE, "w", newline="\n").write("\n".join(sorted(matched)) + "\n")
        print("saved %d matching functions to %s" % (len(matched), os.path.relpath(BASELINE, REPO)))
    elif not a.files and matched - base:
        print("%d newly matching; run with --save to record them" % len(matched - base))
    if lost:
        sys.exit(1)


if __name__ == "__main__":
    main()
