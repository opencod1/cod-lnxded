"""Link cod_lnxded the way retail was, and compare the file with retail section by section.

match_lnxded.py compares functions; this links the whole engine with ld 2.9.1 and looks at everything
else too: where each section lands, .rodata/.data/.bss across objects, .eh_frame, the dynamic sections
(.hash, .dynsym, .dynstr, .gnu.version*, .rel.*, .plt, .got), the crt objects, .comment and .note.

Everything it links besides the engine is built here from source, as for link.py: crt1.o (glibc 2.1.3's
start.S, abi-note.S and init.c, made relocatable together as csu/Makefile does), crti/crtn (link.py),
crtbegin/crtend (gcc-2.95.2's crtstuff.c, the non-PIC ones an executable gets) and libgcc.a (every
member gcc's Makefile puts in it, in its order: libgcc.a is re-archived from `*.o`, so alphabetically).
The shared libraries are Red Hat 6.0's (below), or else stubs written from retail's dynamic symbols: .gnu.version_r says which library
and version each import came from. Most of what retail exports (defined here, version 1) ld exports by
itself: libgcc's -fPIC members load the C++ runtime's type_info objects and functions through the GOT, and
ld 2.9.x makes every symbol a GOT32 relocation names dynamic, even in an executable. The rest (glibc's
libc.so refers to the frame registration functions and _IO_stdin_used) the libc stub refers to: a first
link without those references finds them. Referring to everything retail exports, as this once did, makes
ld see __tf9type_info referenced by a shared object, and tinfo2.o's `call __tf9type_info@PLT` then gets a
PLT slot that retail doesn't have (--all-exports does that, for comparison). -lm -ldl -lpthread (DT_NEEDED's
order) came before the objects: ld numbers dynamic symbols as it meets them, and retail's .dynstr has
the three sonames ahead of every name, and its .dynsym the libraries' symbols in the order the objects
first call them. libc came after, with the driver's -lgcc -lc -lgcc.

The engine objects go in retail's link order, which is its .eh_frame order (lnxded_map.py): each file
goes where most of its functions' bytes match, the files with no functions fill the CIEs with no frames,
then matha.s and snapvector.nasm. Retail has one object more with no functions than we have files, so an
empty one stands in for it. Objects are compiled into build-gcc295/link_lnxded, apart from
match_lnxded.py's, so this can run beside it. Names our objects refer to that nothing defines (a name one
side mangles) are put at 0 with --defsym, so the link goes through without reaching the dynamic sections.

The report: the ELF and program headers, each section's address, size and differing bytes, the objects
whose code is a different size from retail's (by their frames: these move everything after them), then
for .text, .rodata, .data, .gcc_except_table and .eh_frame each object compared with retail's copy of it
(found by its frames for .text, else by its bytes, else as far as the object before it moved), with how
many of the differing bytes are outside the fields ld relocated: those are differences in the object
itself, the rest are addresses that moved.

usage:
    python tools/gcc295/link_lnxded.py [-v] [--no-compile] [--stubs] [--no-stand-in] [--all-exports] [--jobs N]
                                       [--ld LD] [-m EMULATION]
        -v            list every differing object, and the first differing ranges of each
        --no-compile  reuse the engine objects from the last run
        --stubs       link against stubs of the libraries, not Red Hat's glibc (the default when it's extracted)
        --glibc REL   rh60 (the default) or rh62: whose glibc to link against, Red Hat 6.0's glibc-2.1.1-6 or 6.2's
                      glibc-2.1.3-15 (cod_lnxded.rh62). Without rh60's extracted the default is rh62's
        --no-brand    leave EI_OSABI as ld writes it (0) instead of branding the file Linux (3), as retail's is
        --no-stand-in (stubs) don't add the object that names the imports retail has and nothing of ours mentions
        --all-exports (stubs) have the libc stub refer to everything retail exports (the old way: one PLT slot more)
        --ld LD       the linker for the final link: a path, or rh71 / rh62 for Red Hat 7.1's ld 2.10.91.0.2 /
                      6.2's 2.9.5.0.22 (build_rh_ld.py). The default is ld 2.9.1. crt1.o's -r and the library stubs stay
                      ld 2.9.1's either way: they stand in for files built elsewhere. Another ld writes
                      cod_lnxded.<name> (and its .map) beside cod_lnxded.
        -m EMULATION  the final link's emulation (default elf_i386; rh71 also has elf_i386_glibc21)

The libraries are Red Hat 6.0's glibc-2.1.1-6 (libc, libm, libdl, libpthread, ld-linux.so.2 and glibc-devel's
libc_nonshared.a) when tools/gcc295/rpm.py has extracted them into toolchain/src/rh60-glibc and rh60-glibc-devel:
with them every dynamic section is retail's, byte for byte, so retail was linked against them. Red Hat 6.2's
glibc-2.1.3-15 (rh62-glibc, --glibc rh62) gives the same .hash, .dynstr, .gnu.version* and .plt, but .dynsym's imports
take that build's sizes and bindings (malloc 439 bytes, not 306; fork GLOBAL, not WEAK). Its crt1.o, crti.o and crtn.o are byte for byte the
ones built here; crtbegin.o and crtend.o are gcc-2.95.2's, not the egcs-1.1.2 package's.

Otherwise (or with --stubs) the libraries are stubs, as described above. Retail's __finite, __finitef and __finitel
(in .dynsym, no relocation against them) then need an object naming them, a stand-in that makes three PLT slots
retail doesn't have: every ld of the time gives an executable a PLT slot for any function a regular object names
and a shared library defines. The real libraries put them in .dynsym without one.
"""
import argparse
import concurrent.futures
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import link as K
import lnxded_map as L
import match_lnxded as ML

OUT = os.path.join(M.OUT, "link_lnxded")
# never match_lnxded.py's directory, which other runs use
ML.OUT = os.path.join(OUT, "obj")
K.OUT = os.path.join(OUT, "rt")
LD = K.LD
# tools/gcc295/build_rh_ld.py's
LD_RH = {r: os.path.join(M.REPO, "toolchain", "gcc295", "bin", "i686-pc-linux-gnu-ld-%s.exe" % r) for r in ("rh71", "rh62")}
GSRC = K.GSRC
GLIBC = K.GLIBC
GCCINC = K.GCCINC
# the libraries in retail's DT_NEEDED order
LIBS = ("libm.so.6", "libdl.so.2", "libpthread.so.0", "libc.so.6")
# libgcc2.c's members (gcc's Makefile.in), and the C++ ones (cp/Make-lang.in's CXX_LIB2FUNCS): (member, source, flags)
LIB2FUNCS = ("_muldi3 _divdi3 _moddi3 _udivdi3 _umoddi3 _negdi2 _lshrdi3 _ashldi3 _ashrdi3 _ffsdi2 _udiv_w_sdiv "
             "_udivmoddi4 _cmpdi2 _ucmpdi2 _floatdidf _floatdisf _fixunsdfsi _fixunssfsi _fixunsdfdi _fixdfdi "
             "_fixunssfdi _fixsfdi _fixxfdi _fixunsxfdi _floatdixf _fixunsxfsi _fixtfdi _fixunstfdi _floatditf "
             "__gcc_bcmp _varargs __dummy _eprintf _bb _shtab _clear_cache _trampoline __main _exit _ctors _pure").split()
CXX_LIB2FUNCS = [("tinfo.o", "cp/tinfo.cc", []), ("tinfo2.o", "cp/tinfo2.cc", []), ("new.o", "cp/new.cc", []),
                 ("opnew.o", "cp/new1.cc", ["-DL_op_new"]), ("opnewnt.o", "cp/new1.cc", ["-DL_op_newnt"]),
                 ("opvnew.o", "cp/new2.cc", ["-DL_op_vnew"]), ("opvnewnt.o", "cp/new2.cc", ["-DL_op_vnewnt"]),
                 ("opdel.o", "cp/new2.cc", ["-DL_op_delete"]), ("opdelnt.o", "cp/new2.cc", ["-DL_op_delnt"]),
                 ("opvdel.o", "cp/new2.cc", ["-DL_op_vdel"]), ("opvdelnt.o", "cp/new2.cc", ["-DL_op_vdelnt"]),
                 ("exception.o", "cp/exception.cc", ["-fexceptions"])]
EGCS = "egcs-2.91.66 19990314/Linux (egcs-1.1.2 release)"


def low_priority():
    """Below normal, which the compilers inherit, so the other agents' runs come first."""
    if os.name == "nt":
        import ctypes
        k = ctypes.windll.kernel32
        k.SetPriorityClass(k.GetCurrentProcess(), 0x4000)
    else:
        os.nice(10)


def assemble(asm, obj):
    if M.gas.assemble(asm, obj):
        raise SystemExit("assembling " + asm)
    return obj


# --- crt objects ---------------------------------------------------------------------------------------

def crt1():
    """csu/Makefile: start.o, abi-note.o and init.o linked -r. abi-tag.h comes from abi-tags' Linux line
    (0 2.0.0); init.c, which holds _IO_stdin_used, was compiled by egcs like crti."""
    out = K.OUT
    inc = os.path.join(out, "csu")
    os.makedirs(inc, exist_ok=True)
    open(os.path.join(inc, "abi-tag.h"), "w", newline="\n").write("#define ABI_TAG 0,2,0,0\n")
    objs = []
    for name, src in (("start", os.path.join(GLIBC, "sysdeps", "i386", "elf", "start.S")),
                      ("abi-note", os.path.join(GLIBC, "csu", "abi-note.S"))):
        s = os.path.join(out, name + ".s")
        K.run([M.GCC, "-E", "-P", "-xassembler-with-cpp", "-DASSEMBLER", "-I" + inc, src, "-o", s], src)
        objs.append(assemble(s, os.path.join(out, name + ".o")))
    src = os.path.join(GLIBC, "csu", "init.c")
    K.run([M.GCC, "-O2", "-g0", "-DUSE_IN_LIBIO", "-S", src, "-o", "init.s"], src)
    s = os.path.join(out, "init.s")
    text = open(s, encoding="latin1").read().replace("2.95.2 19991024 (release)", EGCS)
    open(s, "w", encoding="latin1", newline="\n").write(text)
    objs.append(assemble(s, os.path.join(out, "init.o")))
    K.run([LD, "-r", "-o", "crt1.o"] + objs, "linking crt1.o")
    return os.path.join(out, "crt1.o")


def crtstuff():
    """crtbegin.o and crtend.o as gcc's Makefile.in builds them for an executable: no -fPIC."""
    flags = ["-O2", "-DIN_GCC", "-g0", "-finhibit-size-directive", "-fno-inline-functions", "-fno-exceptions"] + GCCINC
    src = os.path.join(GSRC, "crtstuff.c")
    return K.gcc(src, "crtbegin.o", flags + ["-DCRT_BEGIN"]), K.gcc(src, "crtend.o", flags + ["-DCRT_END"])


# --- libgcc.a ------------------------------------------------------------------------------------------

def archive(path, members):
    """A System V/GNU ar archive with its symbol table, as `ar rc` and ranlib write it."""
    entries = []
    for m in members:
        e = M.Elf(m)
        syms = []
        if ".symtab" in e.names:
            for name, val, size, info, shndx in e.symbols(".symtab"):
                if name and info >> 4 in (1, 2) and shndx != 0:
                    syms.append(name)
        entries.append((os.path.basename(m), open(m, "rb").read(), syms))

    def header(name, size):
        return ("%-16s%-12d%-6d%-6d%-8o%-10d`\n" % (name, 0, 0, 0, 0o100644, size)).encode()

    names = b"".join(s.encode() + b"\0" for n, d, ss in entries for s in ss)
    count = sum(len(ss) for n, d, ss in entries)
    symsize = 4 + 4 * count + len(names)
    symsize += symsize & 1
    at = 8 + 60 + symsize
    offsets = []
    for n, d, ss in entries:
        offsets += [at] * len(ss)
        at += 60 + len(d) + (len(d) & 1)
    table = struct.pack(">I", count) + b"".join(struct.pack(">I", o) for o in offsets) + names
    table += b"\n" * (symsize - len(table))
    out = [b"!<arch>\n", header("/", symsize), table]
    for n, d, ss in entries:
        out += [header(n + "/", len(d)), d, b"\n" * (len(d) & 1)]
    open(path, "wb").write(b"".join(out))
    return path


def libgcc(jobs):
    """libgcc.a: libgcc2.c's members (_eh with -fexceptions), frame.o, the C++ members, with LIBGCC2_CFLAGS
    (-fPIC from t-linux), archived in the order `*.o` gives them."""
    flags = ["-O2", "-DIN_GCC", "-fPIC", "-DIN_LIBGCC2", "-D__GCC_FLOAT_NOT_NEEDED"] + GCCINC
    cxx = flags + ["-I" + os.path.join(GSRC, "cp", "inc")]
    work = [(os.path.join(GSRC, "libgcc2.c"), n + ".o", flags + ["-DL" + n]) for n in LIB2FUNCS]
    work.append((os.path.join(GSRC, "libgcc2.c"), "_eh.o", flags + ["-DL_eh", "-fexceptions"]))
    work.append((os.path.join(GSRC, "frame.c"), "frame.o", flags))
    work += [(os.path.join(GSRC, src), obj, cxx + extra) for obj, src, extra in CXX_LIB2FUNCS]
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        objs = list(ex.map(lambda w: K.gcc(*w), work))
    objs.sort(key=lambda p: os.path.basename(p))
    return archive(os.path.join(K.OUT, "libgcc.a"), objs)


# --- shared library stubs ------------------------------------------------------------------------------

def imports(retail):
    """[(index, name, value, size, info, shndx, library or None, version or None)] for retail's .dynsym."""
    e = retail
    d = e.d
    ds = e.sec(".dynstr")
    vr = e.sec(".gnu.version_r")
    at = vr[4]
    vers = {}
    while True:
        ver, cnt, file, aux, nxt = struct.unpack_from("<HHIII", d, at)
        a = at + aux
        for i in range(cnt):
            h, fl, other, name, an = struct.unpack_from("<IHHII", d, a)
            vers[other] = (e.str(ds[4], file), e.str(ds[4], name))
            a += an
        if not nxt:
            break
        at += nxt
    gv = e.sec(".gnu.version")
    out = []
    for i, (name, val, size, info, shndx) in enumerate(e.symbols(".dynsym")):
        v = struct.unpack_from("<H", d, gv[4] + 2 * i)[0] & 0x7fff
        lib, ver = vers.get(v, (None, None))
        out.append((i, name, val, size, info, shndx, lib, ver))
    return out


def stubs(retail, exports=None):
    """One stub per library in LIBS. Each defines what retail imported from it, in the version it imported,
    with retail's type, binding and size; libc's also refers to EXPORTS (None: everything retail exports)."""
    syms = imports(retail)
    out = []
    for lib in LIBS:
        mine = [s for s in syms if s[6] == lib]
        asm = ['.version "01.01"', ".text"]
        data = [".data"]
        versions = {}
        for i, name, val, size, info, shndx, l, ver in mine:
            bind = {0: ".local", 1: ".globl", 2: ".weak"}[info >> 4]
            kind = info & 15
            where = data if kind == 1 else asm
            where += ["%s %s" % (bind, name), ".type %s,@%s" % (name, "object" if kind == 1 else "function"),
                      ".size %s,%d" % (name, size), "%s:" % name, ".space %d" % max(size, 1)]
            versions.setdefault(ver, []).append(name)
        if lib == "libc.so.6":
            # what retail exports that a shared library refers to (glibc's libc.so does, to the frame
            # registration functions and _IO_stdin_used). Its own crti's weak __gmon_start__ is why retail's
            # .init calls __gmon_start__ through the PLT.
            data += [".weak __gmon_start__", ".long __gmon_start__"]
            for i, name, val, size, info, shndx, l, ver in syms:
                if name and shndx and l is None and (exports is None or name in exports):
                    data.append(".long %s" % name)
        base = os.path.join(K.OUT, lib.split(".")[0] + "_stub")
        open(base + ".s", "w", newline="\n").write("\n".join(asm + data) + "\n")
        assemble(base + ".s", base + ".o")
        script, prev = [], None
        for ver in sorted(versions):
            # glibc's Versions files end the first node with local: *, so ld's own symbols (_DYNAMIC, _end...) stay local
            script.append("%s { global: %s;%s }%s;" % (ver, "; ".join(versions[ver]), "" if prev else " local: *;",
                                                     " " + prev if prev else ""))
            prev = ver
        open(base + ".ver", "w", newline="\n").write("\n".join(script) + "\n")
        os.makedirs(os.path.join(K.OUT, "lib"), exist_ok=True)
        K.run([LD, "-shared", "-soname", lib, "--version-script", base + ".ver", "-o", os.path.join("lib", lib),
               base + ".o"], "linking the %s stub" % lib)
        out.append(os.path.join(K.OUT, "lib", lib))
    return out


RH62 = os.path.join(M.REPO, "toolchain", "src")


# the Red Hat releases whose glibc can be linked against: (release, glibc version, package)
GLIBCS = {"rh62": ("6.2", "2.1.3", "glibc-2.1.3-15"), "rh60": ("6.0", "2.1.1", "glibc-2.1.1-6")}


def have_real_libs(rel="rh60"):
    return all(os.path.isdir(os.path.join(RH62, rel + d)) for d in ("-glibc", "-glibc-devel"))


def real_libs(rel="rh60"):
    """Red Hat 6.0's glibc-2.1.1-6 libraries, or 6.2's glibc-2.1.3-15 (rel rh62) (rpm.py extracts the glibc and
    glibc-devel packages into toolchain/src/<rel>-glibc and <rel>-glibc-devel), copied under their sonames, which is
    how ld finds what a library needs (-rpath-link). libc.so is glibc-devel's script, GROUP ( libc.so.6 libc_nonshared.a )."""
    release, ver, pkg = GLIBCS[rel]
    lib = os.path.join(RH62, rel + "-glibc", "lib")
    dev = os.path.join(RH62, rel + "-glibc-devel", "usr", "lib")
    if not os.path.isdir(lib) or not os.path.isdir(dev):
        raise SystemExit("no Red Hat %s glibc in toolchain/src (extract %s and %s from Red Hat %s's RPMS with "
                         "tools/gcc295/rpm.py into %s-glibc and %s-glibc-devel)"
                         % (release, pkg, pkg.replace("glibc", "glibc-devel"), release, rel, rel))
    out = os.path.join(OUT, rel + "lib")
    os.makedirs(out, exist_ok=True)
    for so, real in (("libm.so.6", "libm-%s.so" % ver), ("libdl.so.2", "libdl-%s.so" % ver),
                     ("libpthread.so.0", "libpthread-0.8.so"), ("libc.so.6", "libc-%s.so" % ver),
                     ("ld-linux.so.2", "ld-%s.so" % ver)):
        data = open(os.path.join(lib, real), "rb").read()
        open(os.path.join(out, so), "wb").write(data)
    data = open(os.path.join(dev, "libc_nonshared.a"), "rb").read()
    open(os.path.join(out, "libc_nonshared.a"), "wb").write(data)
    return [os.path.join(out, n) for n in LIBS], [os.path.join(out, "libc_nonshared.a")], out


def brand_linux(path):
    """`brandelf -t Linux`: retail's EI_OSABI is 3 (ELFOSABI_LINUX), which no ld of the time writes (FSF 2.9.1, Red Hat's
    2.9.5.0.22 and 2.10.91.0.2 all leave 0), so retail's build branded the file after linking. Only e_ident[7] changes."""
    with open(path, "r+b") as f:
        f.seek(7)
        f.write(bytes([3]))  # ELFOSABI_LINUX


def symbols_of(path):
    """(global symbols PATH defines, global symbols its relocations refer to that it doesn't define)."""
    e = M.Elf(path)
    if ".symtab" not in e.names:
        return set(), set()
    syms = e.symbols(".symtab")
    defined = {s[0] for s in syms if s[0] and s[3] >> 4 and s[4]}
    used = set()
    for n, sec in zip(e.names, e.secs):
        if sec[1] == 9:  # SHT_REL
            for k in range(0, sec[5], 8):
                info = struct.unpack_from("<I", e.d, sec[4] + k + 4)[0]
                name, val, size, sinfo, shndx = syms[info >> 8]
                if name and shndx == 0 and sinfo >> 4 == 1:
                    used.add(name)
    return defined, used


# --- the engine ----------------------------------------------------------------------------------------

def compile_engine(jobs, reuse):
    """{rel: object} for match_lnxded's sources, compiled plain (the object the link gets)."""
    os.makedirs(ML.OUT, exist_ok=True)
    srcs = ML.sources()

    def one(src):
        rel = os.path.relpath(src, ML.SRC).replace(os.sep, "/")
        obj = os.path.join(ML.OUT, os.path.splitext(rel)[0].replace("/", "_") + ".o")
        if reuse and os.path.isfile(obj):
            return rel, obj, []
        o, errs = ML.compile_one(src, ML.FLAGS)
        return rel, o, errs

    out, failed = {}, []
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for rel, o, errs in ex.map(one, srcs):
            if o:
                out[rel] = o
            else:
                failed.append(rel)
                print("%-30s FAILED: %s" % (rel, errs[0][-90:] if errs else "?"))
    return out, failed


def homes(objs, retail):
    """{rel: (retail object, bytes of functions matching there, functions)}: where most of a file's matching
    bytes are. match_lnxded.py's HOME overrides the vote for its look-alike files."""
    by_size = {}
    group = {}
    for g, fs in enumerate(retail.groups):
        for pc, size in fs:
            by_size.setdefault(size, []).append(pc)
            group[pc] = g
    out = {}
    for rel, obj in objs.items():
        funcs = ML.object_functions(obj)
        votes = {}
        for n, body, mask in funcs:
            for pc in by_size.get(len(body), ()):
                if ML.same(body, mask, retail.code(pc, len(body))):
                    g = group[pc]
                    votes[g] = votes.get(g, 0) + len(body)
        home = ML.HOME.get(rel, max(votes, key=votes.get) if votes else None)
        out[rel] = (home, votes.get(home, 0), len(funcs))
    return out


def engine_order(objs, retail, empty):
    """[(label, object)] for the engine in retail's link order, and notes on what didn't fit."""
    notes = []
    h = homes(objs, retail)
    first_runtime = next(g for g, fs in enumerate(retail.groups) if fs and fs[0][0] >= ML.ASSEMBLY["unix/matha.s"])
    slots = {}
    nofuncs = sorted(rel for rel, (g, v, n) in h.items() if n == 0)
    homeless = sorted(rel for rel, (g, v, n) in h.items() if n and g is None)
    for rel, (g, v, n) in h.items():
        if n and g is not None:
            slots.setdefault(g, []).append((-v, rel))
    order = []
    for g in range(first_runtime):
        if not retail.groups[g]:
            if nofuncs:
                rel = nofuncs.pop(0)
                order.append((rel, objs[rel]))
            else:
                order.append(("(empty object)", empty))
                notes.append("CIE %d (no functions): no file without functions left, an empty object stands in" % g)
            continue
        here = sorted(slots.pop(g, []))
        if not here:
            notes.append("object %d (%d functions): no file of ours" % (g, len(retail.groups[g])))
        if len(here) > 1:
            notes.append("object %d: %s all vote for it" % (g, ", ".join(r for v, r in here)))
        order += [(rel, objs[rel]) for v, rel in here]
    for g, here in sorted(slots.items()):
        notes.append("object %d is past the engine's, but %s vote for it; linked at the end" % (g, ", ".join(r for v, r in here)))
        order += [(rel, objs[rel]) for v, rel in sorted(here)]
    for rel in homeless + nofuncs:
        notes.append("%s: no object to put it in; linked at the end" % rel)
        order.append((rel, objs[rel]))
    return order, notes


# --- comparing -----------------------------------------------------------------------------------------

class Image:
    """A linked ELF: its sections, and its bytes by address."""
    def __init__(self, path):
        self.e = M.Elf(path)
        self.d = self.e.d
        self.secs = {n: s for n, s in zip(self.e.names, self.e.secs) if n}

    def at(self, addr, size):
        """Bytes at virtual address ADDR, or None where no section with contents holds them."""
        for n, s in self.secs.items():
            if s[3] and s[1] != 8 and s[3] <= addr and addr + size <= s[3] + s[5]:
                o = s[4] + addr - s[3]
                return self.d[o:o + size]
        return None


def read_map(path):
    """[(output section, input section, address, size, file)] from ld's -Map."""
    out = []
    current = None
    pending = None
    for line in open(path, encoding="latin1"):
        line = line.rstrip("\n")
        m = re.match(r"^(\.\S+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)", line)
        if m:
            current = m.group(1)
            pending = None
            continue
        if re.match(r"^\S", line):
            current = None if not line.startswith(".") else line.split()[0]
            pending = None
            continue
        m = re.match(r"^ (\.\S+|COMMON)\s*$", line)
        if m:
            pending = m.group(1)
            continue
        m = re.match(r"^ (\.\S+|COMMON)?\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$", line)
        if m and current:
            name = m.group(1) or pending
            pending = None
            if name:
                out.append((current, name, int(m.group(2), 16), int(m.group(3), 16), m.group(4).strip()))
    return out


def ranges(a, b):
    """[(start, end)] where bytes A and B differ."""
    out = []
    i, n = 0, min(len(a), len(b))
    while i < n:
        if a[i] != b[i]:
            k = i
            while k < n and a[k] != b[k]:
                k += 1
            out.append((i, k))
            i = k
        else:
            i += 1
    if len(a) != len(b):
        out.append((n, max(len(a), len(b))))
    return out


def find_shift(ours, theirs, addr, size, window=0x8000):
    """Where in retail an object's bytes are, as an offset from ADDR: the first 16 bytes of it that occur
    once near ADDR, searched for in retail. None if no such run is found."""
    data = ours.at(addr, size)
    lo = max(addr - window, 0)
    for k in range(0, max(size - 16, 0) + 1, 16):
        chunk = data[k:k + 16]
        if len(chunk) < 16 or chunk.count(chunk[0]) == 16:
            continue
        for s in theirs.secs.values():
            if not s[3] or s[1] == 8 or not (s[3] <= addr < s[3] + s[5] + window):
                continue
            a = max(lo, s[3])
            hi = min(addr + size + window, s[3] + s[5])
            hay = theirs.d[s[4] + a - s[3]:s[4] + hi - s[3]]
            i = hay.find(chunk)
            if i >= 0 and hay.find(chunk, i + 1) < 0:
                return a + i - k - addr
    return None


_masks = {}


def reloc_mask(path, secname):
    """Offsets in object PATH's section SECNAME that a relocation fills in (4 bytes each). PATH may be
    ld's archive(member) form, whose member was built beside the archive."""
    key = (path, secname)
    if key not in _masks:
        m = re.match(r"^(.*)\((.+)\)$", path)
        obj = os.path.join(os.path.dirname(m.group(1)), m.group(2)) if m else path
        out = set()
        try:
            e = M.Elf(obj)
            rel = ".rel" + secname
            if rel in e.names:
                r = e.sec(rel)
                for k in range(0, r[5], 8):
                    off = struct.unpack_from("<I", e.d, r[4] + k)[0]
                    out.update(range(off, off + 4))
        except (OSError, ValueError, struct.error):
            pass
        _masks[key] = out
    return _masks[key]


def eh_groups(img):
    """[(first pc, last end)] for each CIE in .eh_frame that has frames, in order."""
    out = []
    for c, fs in L.frames(img.e):
        if fs:
            out.append((fs[0][0], fs[-1][0] + fs[-1][1]))
    return out


def compare(path, mapfile, labels, verbose):
    """Print the section table, then for the sections objects contribute to, the objects that differ.
    Returns {section: (differing bytes, notes)}."""
    ours, theirs = Image(path), Image(L.RETAIL)
    result = {}
    ehdr = ranges(ours.d[:52], theirs.d[:52])
    print("ELF header: %s" % ("same" if not ehdr else "differs at %s" % ehdr))
    po, pr = struct.unpack_from("<I", ours.d, 28)[0], struct.unpack_from("<I", theirs.d, 28)[0]
    no, nr = struct.unpack_from("<H", ours.d, 44)[0], struct.unpack_from("<H", theirs.d, 44)[0]
    ph = ranges(ours.d[po:po + 32 * no], theirs.d[pr:pr + 32 * nr])
    print("program headers: %s" % ("same" if not ph else "differ"))
    if ph:
        for i in range(max(no, nr)):
            a = struct.unpack_from("<8I", ours.d, po + 32 * i) if i < no else None
            b = struct.unpack_from("<8I", theirs.d, pr + 32 * i) if i < nr else None
            if a != b:
                print("   %d ours %s\n     retail %s" % (i, a and " ".join("%x" % x for x in a), b and " ".join("%x" % x for x in b)))
    print()
    print("%-18s %10s %8s %8s  %10s %8s %8s  %s" % ("section", "ours addr", "offset", "size", "retail", "offset", "size",
                                                  "differing bytes"))
    names = [n for n in theirs.e.names if n] + [n for n in ours.e.names if n and n not in theirs.secs]
    for n in names:
        if n == ".shstrtab":
            continue
        rs, s = theirs.secs.get(n), ours.secs.get(n)
        if not s or not rs:
            x = s or rs
            print("%-18s %s %#x bytes" % (n, "only ours," if s else "only retail,", x[5]))
            result[n] = (x[5], ["only in %s" % ("ours" if s else "retail")])
            continue
        if rs[1] == 8:
            diff = "(no bytes)" if (s[3], s[5]) == (rs[3], rs[5]) else "(no bytes; placed or sized differently)"
            nd = 0 if (s[3], s[5]) == (rs[3], rs[5]) else abs(s[5] - rs[5]) or 1
        else:
            x = ours.d[s[4]:s[4] + s[5]]
            y = theirs.d[rs[4]:rs[4] + rs[5]]
            nd = sum(1 for i, j in zip(x, y) if i != j) + abs(len(x) - len(y))
            diff = "IDENTICAL" if x == y else "%d (%.2f%%)" % (nd, 100.0 * nd / max(len(y), 1))
        print("%-18s %10x %8x %8x  %10x %8x %8x  %s" % (n, s[3], s[4], s[5], rs[3], rs[4], rs[5], diff))
        result[n] = (nd, [])
    print("file: ours %d bytes, retail %d, %s\n" % (len(ours.d), len(theirs.d), "IDENTICAL" if ours.d == theirs.d else "differ"))

    rows = read_map(mapfile)
    # our .eh_frame's CIEs are the same objects as retail's, in the same order, when the object lists agree
    og, rg = eh_groups(ours), eh_groups(theirs)
    text_shift = {}
    if len(og) == len(rg):
        for (a0, a1), (b0, b1) in zip(og, rg):
            text_shift[a0] = b0 - a0
    else:
        print("our .eh_frame has %d objects with frames, retail's %d: .text is compared by address" % (len(og), len(rg)))
    # what moves everything after it: each object's code against retail's, by its frames (first frame to
    # last frame's end, and how many functions)
    ofr = [fs for c, fs in L.frames(ours.e) if fs]
    rfr = [fs for c, fs in L.frames(theirs.e) if fs]
    textobj = {}
    for out_sec, in_sec, addr, size, f in rows:
        if out_sec == ".text" and size and in_sec == ".text":
            textobj[addr] = labels.get(os.path.normcase(os.path.abspath(f)), os.path.basename(f))
    starts = sorted(textobj)
    moved = []
    for a, b in zip(ofr, rfr):
        sa = a[-1][0] + a[-1][1] - a[0][0]
        sb = b[-1][0] + b[-1][1] - b[0][0]
        if sa != sb or len(a) != len(b):
            k = max([s for s in starts if s <= a[0][0]] or [0])
            moved.append((textobj.get(k, "?"), sa, sb, len(a), len(b)))
    print(".text: %d objects' code is a different size from retail's%s" % (len(moved), ":" if moved else ""))
    for label, sa, sb, na, nb in moved:
        print("  %-34s %6d bytes, retail %6d (%+d)%s" % (label[:34], sa, sb, sa - sb,
              "; %d functions, retail %d" % (na, nb) if na != nb else ""))
    # .bss: ours by object, largest first (retail's split isn't known, only its total)
    bss = {}
    for out_sec, in_sec, addr, size, f in rows:
        if out_sec == ".bss" and size:
            label = labels.get(os.path.normcase(os.path.abspath(f)), os.path.basename(f))
            bss[label] = bss.get(label, 0) + size
    d = ours.secs[".bss"][5] - theirs.secs[".bss"][5]
    if d:
        print(".bss: ours %+#x bytes against retail; the largest of ours: %s" % (d, ", ".join(
            "%s %#x" % kv for kv in sorted(bss.items(), key=lambda kv: -kv[1])[:8])))
    for sec in (".text", ".rodata", ".data", ".gcc_except_table", ".eh_frame", ".ctors", ".dtors", ".bss"):
        if sec not in ours.secs or sec not in theirs.secs:
            continue
        per = {}
        for out_sec, in_sec, addr, size, f in rows:
            if out_sec == sec and size:
                per.setdefault(f, []).append((addr, size, in_sec))
        objects = []
        # objects in address order: one with nothing to find it by is where the one before it was
        last = theirs.secs[sec][3] - ours.secs[sec][3]
        for f, parts in sorted(per.items(), key=lambda kv: min(a for a, s, i in kv[1])):
            label = labels.get(os.path.normcase(os.path.abspath(f)), os.path.basename(f))
            addr = min(a for a, s, i in parts)
            total = sum(s for a, s, i in parts)
            if sec == ".bss":
                continue
            # where retail has this object: its frames say so for .text; elsewhere, a run of its bytes found
            # once nearby; failing both, the same address
            shift = None
            if sec == ".text":
                shift = next((sh for a0, sh in text_shift.items() if addr <= a0 < addr + total), None)
            if shift is None:
                # by default, as far as the object before it moved
                shift = last
                y = b"".join(theirs.at(a + shift, s) or b"" for a, s, i in parts)
                x = b"".join(ours.at(a, s) for a, s, i in parts)
                if x != y and total >= 16:
                    found = find_shift(ours, theirs, addr, total)
                    if found is not None:
                        z = b"".join(theirs.at(a + found, s) or b"" for a, s, i in parts)
                        if sum(1 for i, j in zip(x, z) if i == j) > sum(1 for i, j in zip(x, y) if i == j):
                            shift = found
            last = shift
            nd = nr = 0
            first = None
            for a, size, in_sec in parts:
                x = ours.at(a, size)
                y = theirs.at(a + shift, size)
                if y is None:
                    nd += size
                    continue
                rr = ranges(x, y)
                if rr and first is None:
                    first = (a, in_sec, rr)
                nd += sum(k - i for i, k in rr)
                mask = reloc_mask(f, in_sec)
                nr += sum(1 for i, k in rr for j in range(i, k) if j not in mask)
            objects.append((addr, label, total, nd, shift, first, nr))
        if sec == ".bss":
            continue
        objects.sort()
        bad = [o for o in objects if o[3]]
        moved = [o for o in objects if o[4]]
        # objects whose own bytes differ (not only the addresses ld filled in) first
        bad.sort(key=lambda o: (o[6] == 0, o[0]))
        result[sec] = (result.get(sec, (0, []))[0], [(label, total, nd, shift, nr) for addr, label, total, nd, shift, first, nr in bad])
        if objects:
            print("%s: %d bytes differ in objects, %d of them outside relocated fields" % (
                sec, sum(o[3] for o in objects), sum(o[6] for o in objects)))
        print("%s: %d of %d objects differ from retail's copy%s" % (sec, len(bad), len(objects),
              "; the first that sits elsewhere than retail's is %s (%+#x)" % (moved[0][1], moved[0][4]) if moved else ""))
        for addr, label, total, nd, shift, first, nr in bad[:None if verbose else 30]:
            print("  %-34s at %#x %6d bytes, %6d differ, %6d of them not relocated%s" % (
                label[:34], addr, total, nd, nr, " (retail's copy %+#x away)" % shift if shift else ""))
            if verbose and first:
                a, in_sec, rr = first
                for i, k in rr[:4]:
                    print("      %s+%#x..%#x ours   %s" % (in_sec, i, k, ours.at(a + i, min(k - i, 24)).hex()))
                    y = theirs.at(a + i + shift, min(k - i, 24))
                    print("      %s %s retail %s" % (" " * len(in_sec), " " * 15, y.hex() if y else "-"))
        if len(bad) > 30 and not verbose:
            print("  ... and %d more (-v lists them)" % (len(bad) - 30))
    return result


def dynamic_report(path):
    """What the dynamic sections hold, beside retail's: symbol order, imports, exports."""
    ours, theirs = M.Elf(path), M.Elf(L.RETAIL)
    a = [s[0] for s in ours.symbols(".dynsym")]
    b = [s[0] for s in theirs.symbols(".dynsym")]
    print("\n.dynsym: ours %d symbols, retail %d; %s" % (len(a), len(b), "same order" if a == b else "differ"))
    if a != b:
        sa, sb = set(a), set(b)
        if sa - sb:
            print("  only ours:", " ".join(sorted(sa - sb)[:30]))
        if sb - sa:
            print("  only retail:", " ".join(sorted(sb - sa)[:30]))
        k = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
        print("  first difference at %d: ours %s, retail %s" % (k, a[k:k + 4], b[k:k + 4]))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--no-compile", action="store_true", help="reuse the engine objects from the last run")
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--no-stand-in", action="store_true", help="don't name retail's unreferenced imports")
    ap.add_argument("--all-exports", action="store_true", help="the libc stub refers to everything retail exports")
    ap.add_argument("--ld", default=None, help="the final link's ld: a path, rh71 or rh62 (default: ld 2.9.1)")
    ap.add_argument("-m", dest="emulation", default="elf_i386", help="the final link's emulation")
    ap.add_argument("--stubs", action="store_true", help="link against library stubs, not Red Hat 6.2's glibc")
    ap.add_argument("--glibc", choices=sorted(GLIBCS), default=None,
                    help="whose glibc to link against: Red Hat 6.0's 2.1.1-6 (default) or 6.2's 2.1.3-15")
    ap.add_argument("--no-brand", action="store_true", help="don't set EI_OSABI to Linux after linking")
    a = ap.parse_args()
    final_ld, suffix = LD, ""
    if a.ld:
        final_ld = LD_RH.get(a.ld) or os.path.abspath(a.ld)
        suffix = "." + (a.ld if a.ld in LD_RH else os.path.splitext(os.path.basename(a.ld))[0])
        if not os.path.isfile(final_ld):
            raise SystemExit("no linker at %s%s" % (final_ld, " (run tools/gcc295/build_rh_ld.py --version %s)" % a.ld
                                                    if a.ld in LD_RH else ""))
    if a.emulation != "elf_i386":
        suffix += "." + a.emulation
    if a.glibc is None:
        a.glibc = "rh60" if have_real_libs("rh60") else "rh62"
        default_glibc = True
    else:
        default_glibc = a.glibc == "rh60"
    real = not a.stubs and have_real_libs(a.glibc)
    if a.stubs:
        suffix += ".stubs"
    elif not default_glibc:
        suffix += "." + a.glibc
    low_priority()
    os.makedirs(K.OUT, exist_ok=True)
    os.makedirs(ML.OUT, exist_ok=True)
    retail = ML.Retail()
    objs, failed = compile_engine(a.jobs, a.no_compile)
    empty_c = os.path.join(K.OUT, "empty.c")
    open(empty_c, "w").close()
    empty = K.gcc(empty_c, "empty.o", ML.FLAGS.split())
    order, notes = engine_order(objs, retail, empty)
    asm = [ML.compile_assembly(rel) for rel in ML.ASSEMBLY]
    first = crt1()
    crti, crtn = K.crti_crtn()
    begin, end = crtstuff()
    gcclib = libgcc(a.jobs)
    # what our objects refer to that nothing here defines and retail doesn't import: a name only one side
    # mangles, or a function retail doesn't call. --defsym puts them at 0, so they don't reach the dynamic
    # sections; only the fields that refer to them differ.
    defined, referenced = set(), set()
    members = [os.path.join(K.OUT, f) for f in os.listdir(K.OUT) if f.endswith(".o") and not f.endswith("_stub.o")]
    for p in [first, crti, begin, end, crtn] + [o for l, o in order] + asm + members:
        d, r = symbols_of(p)
        defined |= d
        if p not in members:
            referenced |= r
    retail_names = {s[1] for s in imports(retail.e)}
    extra = sorted(referenced - defined - retail_names - {"_GLOBAL_OFFSET_TABLE_"})
    nonshared, rpath = [], []
    if real:
        libs, nonshared, d = real_libs(a.glibc)
        rpath = ["-rpath-link", os.path.relpath(d, OUT), "-L", os.path.relpath(d, OUT)]  # relative: ld splits the path list at ":"
    else:
        libs = stubs(retail.e, None if a.all_exports else ())
    out = os.path.join(OUT, "cod_lnxded" + suffix)
    mapfile = os.path.join(OUT, "cod_lnxded%s.map" % suffix)

    def link(more):
        cmd = ([final_ld, "-m", a.emulation, "-dynamic-linker", "/lib/ld-linux.so.2", "-s", "-o", out, "-Map", mapfile] + rpath
               + ["--defsym=%s=0" % n for n in extra] + [first, crti, begin] + libs[:3]
               + [o for l, o in order] + asm + [gcclib, libs[3]] + nonshared + [gcclib] + more + [end, crtn])
        r = subprocess.run(cmd, stderr=subprocess.PIPE, stdout=subprocess.PIPE, text=True, cwd=OUT)
        if r.returncode:
            raise SystemExit("linking failed:\n%s%s" % (r.stdout[-3000:], r.stderr[-3000:]))
        if r.stderr.strip():
            print(r.stderr.strip()[-2000:])

    link([])
    ours = M.Elf(out).symbols(".dynsym")
    ours_dyn = {s[0] for s in ours}
    # what retail exports and this link didn't: a shared library refers to it, so the libc stub does
    exported = {s[0] for s in ours if s[4]}
    wanted = [s[1] for s in imports(retail.e) if s[1] and s[5] and s[6] is None and s[1] not in exported]
    # imports retail has that nothing of ours mentions (__finite, __finitef and __finitel are in retail's .dynsym
    # with no relocation against them). Unless --no-stand-in, an object naming them stands in, so the dynamic
    # sections can be compared; it gives them PLT slots retail doesn't have.
    missing = [s[1] for s in imports(retail.e) if s[6] and s[5] == 0 and s[1] not in ours_dyn]
    more = []
    if missing and not a.no_stand_in and not real:
        s = os.path.join(K.OUT, "stand_in.s")
        open(s, "w", newline="\n").write("".join("\t.globl %s\n" % n for n in missing))
        more = [assemble(s, os.path.join(K.OUT, "stand_in.o"))]
    if real:
        wanted = []
    if wanted and not a.all_exports:
        libs = stubs(retail.e, set(wanted))
    if more or (wanted and not a.all_exports):
        link(more)
    if not a.no_brand:
        brand_linux(out)
    if final_ld != LD:
        print("final link with %s -m %s" % (final_ld, a.emulation))
    print("linked %s: %d engine objects (%d files failed to compile), against %s" % (
        out, len(order), len(failed), "Red Hat %s's glibc %s" % GLIBCS[a.glibc][:2] if real else "library stubs"))
    for n in notes:
        print("  note:", n)
    if extra:
        print("  %d symbols referred to that nothing defines and retail doesn't import (put at 0): %s"
              % (len(extra), " ".join(extra)))
    if wanted and not a.all_exports:
        print("  the libc stub refers to %d of retail's exports: %s" % (len(wanted), " ".join(wanted)))
    if missing:
        print("  retail imports %d symbols nothing of ours mentions: %s%s" % (len(missing), " ".join(missing),
              "" if a.no_stand_in or real else " (a stand-in object names them; --no-stand-in leaves them out)"))
    print()
    labels = {os.path.normcase(os.path.abspath(o)): l for l, o in order}
    for p, l in [(first, "crt1.o"), (crti, "crti.o"), (begin, "crtbegin.o"), (end, "crtend.o"), (crtn, "crtn.o")]:
        labels[os.path.normcase(os.path.abspath(p))] = l
    for p, rel in zip(asm, ML.ASSEMBLY):
        labels[os.path.normcase(os.path.abspath(p))] = rel
    compare(out, mapfile, labels, a.v)
    dynamic_report(out)


if __name__ == "__main__":
    main()
