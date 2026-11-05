"""Link game.mp.i386.so the way retail was, and compare it with retail section by section.

It builds what retail linked besides the game: crti/crtn from glibc 2.1.3, crtbeginS/crtendS and
libgcc's exception code from gcc-2.95.2. Nothing there comes from retail. The libc.so.6 it links
against is a stub written from retail's undefined symbols, so that ld gives them the same types,
sizes and version; we don't have Red Hat's.

crti and crtn are the first and last objects, and retail's .comment says they were compiled by
egcs-1.1.2, with glibc's i386 tuning. We have no egcs, so 2.95.2's output gets what differs:
its .ident, the epilogue's restore, and the weak declaration ahead of _init.

usage:
    python tools/gcc295/link.py [-v]
"""
import argparse
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import sections as X

TC = os.path.join(M.REPO, "toolchain")
LD = os.path.join(TC, "gcc295", "bin", "i686-pc-linux-gnu-ld.exe")
GSRC = os.path.join(TC, "src", "gcc-2.95.2", "gcc")
GBLD = os.path.join(TC, "build", "gcc")
GLIBC = os.path.join(TC, "src", "glibc-2.1.3")
OUT = os.path.join(M.OUT, "link")
GCCINC = ["-I" + GBLD, "-I" + GSRC, "-I" + os.path.join(GSRC, "config"), "-I" + os.path.join(TC, "src", "gcc-2.95.2", "include")]


def run(cmd, what):
    r = subprocess.run(cmd, stderr=subprocess.PIPE, stdout=subprocess.PIPE, text=True, cwd=OUT)
    if r.returncode:
        raise SystemExit("%s failed:\n%s%s" % (what, r.stdout[-2000:], r.stderr[-2000:]))
    return r.stdout


def gcc(src, out, flags):
    """Compile to assembly and through our gas, so that the object is as the game's are."""
    asm = out[:-2] + ".s"
    run([M.GCC] + flags + M.system_includes() + ["-S", src, "-o", asm], src)
    if M.gas.assemble(os.path.join(OUT, asm), os.path.join(OUT, out)):
        raise SystemExit("assembling " + asm)
    return os.path.join(OUT, out)


def crtstuff():
    flags = ["-O2", "-DIN_GCC", "-fPIC", "-finhibit-size-directive", "-fno-inline-functions",
             "-fno-exceptions", "-g0", "-DCRTSTUFFS_O"] + GCCINC
    src = os.path.join(GSRC, "crtstuff.c")
    begin = gcc(src, "crtbeginS.o", flags + ["-DCRT_BEGIN"])
    end = gcc(src, "crtendS.o", flags + ["-DCRT_END"])
    # retail's crtbeginS mentions __throw too, next in its symbols, which only shows in .dynsym's order
    asm = os.path.join(OUT, "crtbeginS.s")
    open(asm, "a", newline="\n").write("\t.weak\t__throw\n")
    if M.gas.assemble(asm, begin):
        raise SystemExit("assembling crtbeginS")
    return begin, end


def crti_crtn():
    """glibc's csu/Makefile: one compile of initfini.c, split by sed into the two files. Retail's
    has no PIC thunk and uses leave, so it was tuned for the i386. defs.h, which the Makefile
    generates from the code, defines ALIGN as the largest .align and END_* as nothing on ELF."""
    src = os.path.join(GLIBC, "csu", "initfini.c")
    run([M.GCC, "-O2", "-g0", "-fPIC", "-mcpu=i386", "-mpreferred-stack-boundary=2", "-DWEAK_GMON_START", "-fno-inline-functions",
         "-finhibit-size-directive", "-fno-exceptions"] + M.system_includes() + ["-S", src, "-o", "initfini.s"], src)
    text = open(os.path.join(OUT, "initfini.s"), encoding="latin1").read()
    text = re.sub(r'^#include "defs.h"$', "", text, flags=re.M)
    text = re.sub(r"^\s*ALIGN$", "\t.align 4", text, flags=re.M)
    text = re.sub(r"^\s*END_(INIT|FINI)$", "", text, flags=re.M)
    text = text.replace("2.95.2 19991024 (release)", "egcs-2.91.66 19990314/Linux (egcs-1.1.2 release)")
    text = text.replace("\tpopl %ebx\n\tleave\n", "\tmovl -4(%ebp),%ebx\n\tleave\n")
    text = text.replace("/*@HEADER_ENDS*/", "\t.weak __gmon_start__\n/*@HEADER_ENDS*/", 1)
    lines = text.split("\n")

    def pick(tag):
        out, on, n = [], True, len(lines)
        i = 0
        # '1,/@HEADER_ENDS/p', '/@_.*_tag_BEGINS/,/@_.*_tag_ENDS/p', '/@TRAILER_BEGINS/,$p'
        while i < n and "@HEADER_ENDS" not in lines[i]:
            out.append(lines[i])
            i += 1
        out.append(lines[i])
        inside = False
        trailer = False
        for l in lines[i + 1:]:
            if "@TRAILER_BEGINS" in l:
                trailer = True
            if re.search(r"@_.*_%s_BEGINS" % tag, l):
                inside = True
            if inside or trailer:
                out.append(l)
            if re.search(r"@_.*_%s_ENDS" % tag, l):
                inside = False
        return "\n".join(out) + "\n"

    objs = []
    for name, tag in (("crti", "PROLOG"), ("crtn", "EPILOG")):
        asm = os.path.join(OUT, name + ".s")
        open(asm, "w", encoding="latin1", newline="\n").write(pick(tag))
        if M.gas.assemble(asm, os.path.join(OUT, name + ".o")):
            raise SystemExit("assembling " + asm)
        objs.append(os.path.join(OUT, name + ".o"))
    return objs


def libgcc():
    """The members retail pulled from libgcc.a, with the flags gcc's Makefile gives them: only
    the LIB2FUNCS_EH ones get -fexceptions."""
    flags = ["-O2", "-DIN_GCC", "-fPIC", "-DIN_LIBGCC2", "-D__GCC_FLOAT_NOT_NEEDED"] + GCCINC
    return [gcc(os.path.join(GSRC, "libgcc2.c"), "_eh.o", flags + ["-DL_eh", "-fexceptions"]),
            gcc(os.path.join(GSRC, "frame.c"), "frame.o", flags)]


def libc_stub(retail):
    """libc.so.6 with retail's undefined symbols, in version GLIBC_2.0."""
    undefined = [s for s in retail.symbols(".dynsym") if s[0] and s[4] == 0 and s[0] != "__gmon_start__"]
    aliases = {"___brk_addr": "__curbrk"}
    asm = ['.version "01.01"', ".text"]
    data = [".data"]
    for name, val, size, info, shndx in undefined:
        # ___brk_addr is a weak alias of __curbrk, which ld follows to the strong name
        bind = ".globl" if name in aliases.values() else {0: ".local", 1: ".globl", 2: ".weak"}[info >> 4]
        kind = info & 15
        asm_target = data if kind == 1 else asm
        asm_target.append("%s %s" % (bind, name))
        asm_target.append(".type %s,@%s" % (name, "object" if kind == 1 else "function"))
        asm_target.append(".size %s,%d" % (name, size))
        if name in aliases.values():
            continue
        if name in aliases:
            asm_target.append("%s:" % aliases[name])
        asm_target.append("%s:" % name)
        asm_target.append(".space %d" % max(size, 1))
    s = os.path.join(OUT, "libc_stub.s")
    open(s, "w", newline="\n").write("\n".join(asm + data) + "\n")
    o = os.path.join(OUT, "libc_stub.o")
    if M.gas.assemble(s, o):
        raise SystemExit("assembling the libc stub")
    ver = os.path.join(OUT, "libc_stub.ver")
    open(ver, "w", newline="\n").write("GLIBC_2.0 { global: *; };\n")
    run([LD, "-shared", "-soname", "libc.so.6", "--version-script", "libc_stub.ver", "-o", "libc.so.6", "libc_stub.o"],
        "linking the libc stub")
    return os.path.join(OUT, "libc.so.6")


def section_table(path):
    e = M.Elf(path)
    out = {}
    for n in e.names:
        if n:
            s = e.sec(n)
            out[n] = s
    return e, out


def compare(path):
    a, sa = section_table(path)
    b, sb = section_table(M.RETAIL)
    print("%-16s %10s %8s  %10s %8s  %s" % ("section", "ours addr", "size", "retail", "size", "same bytes"))
    for n in b.names:
        if not n or n == ".shstrtab":
            continue
        rs = sb[n]
        if n not in sa:
            print("%-16s %10s %8s  %10x %8x" % (n, "-", "-", rs[3], rs[5]))
            continue
        s = sa[n]
        x = a.d[s[4]:s[4] + s[5]]
        y = b.d[rs[4]:rs[4] + rs[5]]
        same = "" if rs[1] == 8 else "%d (%.2f%%)" % (sum(1 for i, j in zip(x, y) if i == j),
                                                      100.0 * sum(1 for i, j in zip(x, y) if i == j) / max(len(y), 1))
        print("%-16s %10x %8x  %10x %8x  %s" % (n, s[3], s[5], rs[3], rs[5], same))
    for n in a.names:
        if n and n not in sb:
            print("%-16s only ours, %x bytes" % (n, sa[n][5]))
    x, y = a.d, b.d
    print("file: ours %d bytes, retail %d, %s" % (len(x), len(y), "IDENTICAL" if x == y else "differ"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    R = M.retail_funcs()
    retail = M.Elf(M.RETAIL)
    crti, crtn = crti_crtn()
    begin, end = crtstuff()
    runtime = libgcc()
    stub = libc_stub(retail)
    # g_scr_import_mp.c has nothing in it here: Scr_FarHook is in g_scr_imports_lnxded.c
    order = [(s, o) for s, o in X.link_order(R, M.game_sources()) if "g_scr_import_mp" not in s]
    # retail has two objects with nothing in them, which only show as their own .eh_frame CIEs,
    # .comment and .note: one first, one ahead of g_misc
    empty = os.path.join(OUT, "empty.c")
    open(empty, "w").close()
    nothing = gcc(empty, "empty.o", M.DEFAULT_FLAGS.split())
    game = [nothing]
    for s, o in order:
        if "g_misc_mp" in s:
            game.append(nothing)
        game.append(o)
    out = os.path.join(OUT, "game.mp.i386.so")
    print(run([LD, "-shared", "-s", "-o", out, crti, begin] + game + runtime + [stub, end, crtn], "linking"))
    compare(out)


if __name__ == "__main__":
    main()
