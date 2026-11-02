"""Compile game-module sources with GCC 2.95.2 and compare each function's bytes with retail.

Retail game.mp.i386.so is stripped, but its .dynsym gives every global function's address
and size. Each source file is compiled to assembly with toolchain/gcc295 and assembled
with zig (clang's assembler); every global function in the object is then compared with
retail's bytes. Relocated fields in our object (4 bytes each) are masked: retail holds
link-time values there.

usage:
    python tools/gcc295/match.py [files...] [--flags "..."] [-v] [--diff NAME]
    files default to the game module's sources (CMakeLists.txt's game target).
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
# Retail's flags as far as the code shows: -O3 (small functions inlined), frame pointer kept,
# inline fsqrt (-ffast-math), default -mcpu=pentiumpro of an i686-pc-linux-gnu compiler.
DEFAULT_FLAGS = "-O3 -ffast-math -DNDEBUG -DGAMEDLL"


def zig():
    import ziglang
    return os.path.join(os.path.dirname(ziglang.__file__), "zig.exe")


def glibc_includes():
    import ziglang
    inc = os.path.join(os.path.dirname(ziglang.__file__), "lib", "libc", "include")
    return ["-I" + os.path.join(inc, d) for d in
            ("x86-linux-gnu", "generic-glibc", "x86-linux-any", "any-linux-any")]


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


def retail_funcs():
    e = Elf(RETAIL)
    text = e.sec(".text")
    out = {}
    for name, val, size, info, shndx in e.symbols(".dynsym"):
        if (info & 15) == 2 and shndx and size:
            off = val - text[3] + text[4]
            out[name] = (val, e.d[off:off + size])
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
    for name, val, size, info, shndx in e.symbols(".symtab"):
        if (info & 15) == 2 and (info >> 4) in (1, 2) and size and 0 < shndx < len(e.secs):
            s = e.secs[shndx]
            b = e.d[s[4] + val:s[4] + val + size]
            mask = {o - val for o in relocs.get(shndx, ()) if val <= o < val + size}
            out[name] = (b, mask)
    return out


def compile_one(src, flags, verbose):
    base = os.path.splitext(os.path.basename(src))[0]
    os.makedirs(OUT, exist_ok=True)
    asm = os.path.join(OUT, base + ".s")
    obj = os.path.join(OUT, base + ".o")
    cmd = [GCC] + flags.split() + glibc_includes() + ["-S", src, "-o", asm]
    r = subprocess.run(cmd, stderr=subprocess.PIPE, text=True)
    errs = [l for l in r.stderr.splitlines() if "warning:" not in l and "In file included" not in l
            and not l.strip().startswith("from ")]
    if r.returncode != 0:
        sys.stderr.write("gcc failed: %s\n%s\n" % (src, "\n".join(errs[:20])))
        return None
    if gas.assemble(asm, obj):
        sys.stderr.write("assembler failed: %s\n" % src)
        return None
    return obj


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
    a = ["%-22s %s %s" % (i.bytes.hex(), i.mnemonic, i.op_str) for i in md.disasm(ours[0], 0)]
    b = ["%-22s %s %s" % (i.bytes.hex(), i.mnemonic, i.op_str) for i in md.disasm(theirs[1], 0)]
    print("== %s: ours %d bytes, retail %d bytes" % (name, len(ours[0]), len(theirs[1])))
    for k in range(max(len(a), len(b))):
        x = a[k] if k < len(a) else ""
        y = b[k] if k < len(b) else ""
        print("%s %-50s | %s" % (" " if x.split(" ")[1:] == y.split(" ")[1:] else "*", x[:50], y[:50]))


def game_sources():
    import glob
    srcs = sorted(glob.glob(os.path.join(REPO, "src", "game_mp", "*.c")))
    srcs += [os.path.join(REPO, "src", "universal", f) for f in
             ("com_math.c", "q_shared.c", "q_parse.c", "com_math_lnxded.c")]
    return srcs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("--flags", default=DEFAULT_FLAGS)
    ap.add_argument("-v", action="store_true", help="list every function")
    ap.add_argument("--diff", action="append", default=[], help="disassemble NAME side by side")
    a = ap.parse_args()
    files = a.files or game_sources()
    R = retail_funcs()
    totals = {"match": 0, "differs": 0, "size": 0, "missing": 0}
    nbytes = [0, 0]
    for src in files:
        obj = compile_one(src, a.flags, a.v)
        if not obj:
            continue
        O = object_funcs(obj)
        res = {}
        for n, f in O.items():
            if n not in R:
                continue
            res[n] = compare(f, R[n])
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
    t = sum(totals[k] for k in ("match", "differs", "size"))
    print("\nfunctions: %d match, %d same size but differ, %d different size (of %d)"
          % (totals["match"], totals["differs"], totals["size"], t))
    if nbytes[1]:
        print("bytes in matching functions: %d / %d (%.1f%%)" % (nbytes[0], nbytes[1], 100.0 * nbytes[0] / nbytes[1]))


if __name__ == "__main__":
    main()
