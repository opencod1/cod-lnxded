"""Build Red Hat's GNU ld (7.1's binutils 2.10.91.0.2-3, or 6.2's 2.9.5.0.22) as another Windows-hosted linker
for i686-pc-linux-gnu.

build.py's ld is FSF binutils 2.9.1's. Retail cod_lnxded was more likely linked on Red Hat 7.x with its compat
packages for 6.2 (egcs-1.1.2 crt, glibc 2.1.3): Red Hat 7.1 shipped H.J. Lu's binutils 2.10.91.0.2 with three
patches (binutils.spec, in this order): binutils-2.10.1.0.7-oformat.patch (-p0), binutils-2.10.91.0.2-glibc21.patch
(-p1: the elf_i386_glibc21 emulation for the compat glibc) and binutils-2.10.91.0.2-bgroup.patch (-p1). This builds
that ld, with all three of its emulations (elf_i386, the default, i386linux and elf_i386_glibc21), beside ld 2.9.1:
nothing build.py installs is touched.

--version rh62 builds Red Hat 6.2's instead: H.J. Lu's binutils 2.9.5.0.22 with the spec's three patches,
binutils-2.9.5.0.19-sparc.patch (-p1), binutils-2.9.5.0.19-sparc2.patch (-p1) and binutils-2.9.5.0.22-ldsymver.patch
(-p0) (the spec lists a fourth, sortsize, for nm, but doesn't apply it). Its emulations are elf_i386 and i386linux.
Everything below then reads rh62 for rh71 and rh62-binutils/ for rh7x-binutils-2.10.91.0.2-3/.

The binutils tarball has no ldgram.c/ldlex.c, so bison 1.28 and flex 2.5.4a (Red Hat 7.x's, with Red Hat's two
flex patches) are built first and generate them. flex builds from its initscan.c, as its Makefile's first stage
does; its parse.c comes from bison.

Layout (toolchain/ is git-ignored):
  src/rh7x-binutils-2.10.91.0.2-3/  binutils.spec and the patches        (input, untouched)
  src/binutils-2.10.91.0.2/         the tarball, extracted               (input, untouched)
  src/rh7x-bison-1.28-5/bison-1.28.tar.gz, src/rh7x-flex-2.5.4a-13/flex-2.5.4a.tar.gz (+ Red Hat's flex patches)
  src/bison-1.28/, src/flex-2.5.4/  those tarballs, extracted here       (untouched)
  build/bison/, build/flex/         the generators (flex: a patched copy of its sources)
  build/binutils-rh71/src/          a copy of binutils-2.10.91.0.2 with Red Hat's patches applied (by GNU patch,
                                    the spec's -p levels; PATCHED records it)
  build/binutils-rh71/{libiberty,bfd,ld}/  configure + objects (binutils' own libiberty, not gcc's)
  gcc295/bin/i686-pc-linux-gnu-ld-rh71.exe
  gcc295/rh71/i686-pc-linux-gnu/lib/ldscripts/   its linker scripts (also compiled in: configure's
                                    EMULATION_LIBPATH has elf_i386 and elf_i386_glibc21, as on Red Hat)

Windows-host fixes, as build.py's: binary-mode fopen in bfd and ld (USE_BINARY_FOPEN), configure under bash with
toolchain/bin/hostcc. Unlike build.py's ld 2.9.1, bfd is NOT patched (no weak alias change): this is Red Hat's ld
as it was.

usage: python tools/gcc295/build_rh_ld.py [-j N] [--version rh71|rh62]
needs build.py to have run first (toolchain/bin/hostcc, hostld).
"""
import argparse
import os
import shutil
import subprocess
import sys
import tarfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build as B
from build import ZIG, run, newer, compile_many, link, make_var, TC, BLD, TARGET

SRCROOT = os.path.join(TC, "src")
BISONTGZ = os.path.join(SRCROOT, "rh7x-bison-1.28-5", "bison-1.28.tar.gz")
FLEXPKG = os.path.join(SRCROOT, "rh7x-flex-2.5.4a-13")
FLEXTGZ = os.path.join(FLEXPKG, "flex-2.5.4a.tar.gz")
BISONSRC = os.path.join(SRCROOT, "bison-1.28")
FLEXSRC = os.path.join(SRCROOT, "flex-2.5.4")
BISONBLD = os.path.join(BLD, "bison")
FLEXBLD = os.path.join(BLD, "flex")
PREFIX = os.path.join(TC, "gcc295")
# each Red Hat release: (binutils version, its package directory, binutils.spec's patches: (patch, -p level, -b suffix))
RELEASES = {
    "rh71": ("2.10.91.0.2", "rh7x-binutils-2.10.91.0.2-3",
             (("binutils-2.10.1.0.7-oformat.patch", 0, ".oformat"),
              ("binutils-2.10.91.0.2-glibc21.patch", 1, ".glibc21"),
              ("binutils-2.10.91.0.2-bgroup.patch", 1, ".bgroup"))),
    "rh62": ("2.9.5.0.22", "rh62-binutils",
             (("binutils-2.9.5.0.19-sparc.patch", 1, None),
              ("binutils-2.9.5.0.19-sparc2.patch", 1, None),
              ("binutils-2.9.5.0.22-ldsymver.patch", 0, None))),
}


def select(release):
    """Point the paths below at RELEASE's binutils."""
    global RELEASE, VERSION, RHPKG, BUSRC, RH, RHSRC, LDEXE, LIBDIR, PATCHES
    RELEASE = release
    VERSION, pkg, PATCHES = RELEASES[release]
    RHPKG = os.path.join(SRCROOT, pkg)
    BUSRC = os.path.join(SRCROOT, "binutils-" + VERSION)
    RH = os.path.join(BLD, "binutils-" + release)
    RHSRC = os.path.join(RH, "src")
    LDEXE = os.path.join(PREFIX, "bin", TARGET + "-ld-%s.exe" % release)
    LIBDIR = os.path.join(PREFIX, release, TARGET, "lib")  # holds ldscripts/


select("rh71")
FLEX_PATCHES = (("flex-2.5.4a-skel.patch", 1, None), ("flex-2.5.4-glibc22.patch", 1, ".glibc22"))


def sh_path(p):
    p = os.path.abspath(p)
    return "/" + p[0].lower() + p[2:].replace("\\", "/")


def fwd(p):
    return os.path.abspath(p).replace("\\", "/")


def extract(tgz, top):
    """TGZ into SRCROOT (its top directory TOP), skipping links and anything outside SRCROOT."""
    if os.path.isdir(os.path.join(SRCROOT, top)):
        return
    print("extracting", os.path.basename(tgz))
    root = os.path.realpath(SRCROOT)
    with tarfile.open(tgz) as t:
        for m in t.getmembers():
            dest = os.path.realpath(os.path.join(root, m.name))
            if not dest.startswith(root + os.sep) or not (m.isfile() or m.isdir()):
                continue
            if m.isdir():
                os.makedirs(dest, exist_ok=True)
                continue
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            with open(dest, "wb") as out:
                out.write(t.extractfile(m).read())
            os.utime(dest, (m.mtime, m.mtime))


def apply_patches(tree, patches, pkgdir):
    """GNU patch (Git Bash's), as rpm's %patch runs it, once: the stamp file records what was applied."""
    stamp = os.path.join(tree, "PATCHED")
    want = "".join("%s -p%d\n" % (p, lvl) for p, lvl, b in patches)
    if os.path.exists(stamp):
        if open(stamp).read() != want:
            raise SystemExit("%s was patched differently; delete it to start again" % tree)
        return
    for p, lvl, suffix in patches:
        print("  patch -p%d < %s" % (lvl, p))
        cmd = "patch -p%d -s%s -i '%s'" % (lvl, " -b -z %s" % suffix if suffix else "", sh_path(os.path.join(pkgdir, p)))
        run(["bash", "-c", cmd], tree)
    open(stamp, "w").write(want)


# --- bison 1.28 -------------------------------------------------------------------------------------------

BISON_CONFIG = """/* config.h for bison 1.28 on a Windows host (written by tools/gcc295/build_rh_ld.py) */
#ifndef CONFIG_H
#define CONFIG_H
#define HAVE_ALLOCA 1
#define HAVE_MALLOC_H 1
#define STDC_HEADERS 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_MEMORY_H 1
#define HAVE_LIMITS_H 1
#define HAVE_CTYPE_H 1
#define HAVE_LOCALE_H 1
#define HAVE_UNISTD_H 1
#define HAVE_STRCHR 1
#define HAVE_STRDUP 1
#define HAVE_GETCWD 1
#define HAVE_PUTENV 1
#define HAVE_SETLOCALE 1
#define VERSION_STRING "GNU Bison version 1.28"
#define PACKAGE "bison"
#define VERSION "1.28"
#define XPFILE "%s/bison.simple"
#define XPFILE1 "%s/bison.hairy"
#define LOCALEDIR "/usr/share/locale"
#define PROTOTYPES 1
#if defined(PROTOTYPES) || defined(__cplusplus)
# define PARAMS(p) p
#else
# define PARAMS(p) ()
#endif
#endif
"""


def build_bison():
    extract(BISONTGZ, "bison-1.28")
    os.makedirs(BISONBLD, exist_ok=True)
    d = fwd(BISONBLD)
    cfg = os.path.join(BISONBLD, "config.h")
    text = BISON_CONFIG % (d, d)
    if not os.path.exists(cfg) or open(cfg).read() != text:
        open(cfg, "w", newline="\n").write(text)
    # src/Makefile.in: bison.simple is bison.s1 with the version filled in
    s1 = open(os.path.join(BISONSRC, "src", "bison.s1"), encoding="latin1").read()
    s1 = s1.replace("@bison_version@", "1.28")
    open(os.path.join(BISONBLD, "bison.simple"), "w", encoding="latin1", newline="\n").write(s1)
    shutil.copyfile(os.path.join(BISONSRC, "src", "bison.hairy"), os.path.join(BISONBLD, "bison.hairy"))
    names = ("LR0 allocate closure conflicts derives files getargs gram lalr lex main nullable output print reader "
             "reduce symtab warshall getopt getopt1").split()
    flags = ["-DHAVE_CONFIG_H", "-I.", "-I" + os.path.join(BISONSRC, "src"), "-I" + os.path.join(BISONSRC, "intl")]
    compile_many([(os.path.join(BISONSRC, "src", n + ".c"), n + ".o", flags) for n in names], BISONBLD)
    link("bison.exe", [n + ".o" for n in names], BISONBLD)
    os.makedirs(os.path.join(BISONBLD, "tmp"), exist_ok=True)
    return os.path.join(BISONBLD, "bison.exe")


def bison(exe, y, out_c, out_h, cwd):
    """`bison -y -d Y` (ylwrap's y.tab.c/y.tab.h renamed). bison's temporary files go in TEMP on Windows."""
    if not newer(os.path.join(cwd, out_c), y, exe):
        return
    env = dict(os.environ, TEMP=fwd(os.path.join(BISONBLD, "tmp")) + "/", Temp=fwd(os.path.join(BISONBLD, "tmp")) + "/")
    r = subprocess.run([exe, "-y", "-d", y], cwd=cwd, env=env, stderr=subprocess.PIPE, text=True)
    if r.returncode:
        raise SystemExit("bison %s failed:\n%s" % (y, r.stderr))
    if r.stderr.strip():
        print("  bison:", r.stderr.strip())
    os.replace(os.path.join(cwd, "y.tab.c"), os.path.join(cwd, out_c))
    os.replace(os.path.join(cwd, "y.tab.h"), os.path.join(cwd, out_h))


# --- flex 2.5.4a ------------------------------------------------------------------------------------------

FLEX_CONFIG = """/* config.h for flex 2.5.4 on a Windows host (written by tools/gcc295/build_rh_ld.py) */
#define STDC_HEADERS 1
#define HAVE_MALLOC_H 1
#define HAVE_STRING_H 1
#define HAVE_SYS_TYPES_H 1
"""


def build_flex(bison_exe):
    extract(FLEXTGZ, "flex-2.5.4")
    if not os.path.isdir(FLEXBLD):
        shutil.copytree(FLEXSRC, FLEXBLD)
    apply_patches(FLEXBLD, FLEX_PATCHES, FLEXPKG)
    b = FLEXBLD
    cfg = os.path.join(b, "config.h")
    if not os.path.exists(cfg) or open(cfg).read() != FLEX_CONFIG:
        open(cfg, "w", newline="\n").write(FLEX_CONFIG)
    # Makefile.in: parse.c from parse.y (minus the malloc declaration), scan.c is initscan.c (.bootstrap)
    if newer(os.path.join(b, "parse.c"), os.path.join(b, "parse.y"), bison_exe):
        bison(bison_exe, "parse.y", "parse.tmp", "parse.h", b)
        lines = open(os.path.join(b, "parse.tmp"), encoding="latin1").read().splitlines(True)
        import re
        lines = [l for l in lines if not re.search(r"extern char.*malloc", l)]
        open(os.path.join(b, "parse.c"), "w", encoding="latin1", newline="").write("".join(lines))
        os.remove(os.path.join(b, "parse.tmp"))
    if newer(os.path.join(b, "scan.c"), os.path.join(b, "initscan.c")):
        shutil.copyfile(os.path.join(b, "initscan.c"), os.path.join(b, "scan.c"))
    # (libfl.a's libmain.o and libyywrap.o are for the scanners flex writes; flex itself needs neither)
    names = "ccl dfa ecs gen main misc nfa parse scan skel sym tblcmp yylex".split()
    compile_many([(os.path.join(b, n + ".c"), n + ".o", ["-I."]) for n in names], b)
    link("flex.exe", [n + ".o" for n in names], b)
    return os.path.join(b, "flex.exe")


def flex(exe, l, out_c, cwd):
    """`flex L` then lex.yy.c renamed (ld's Makefile rule)."""
    if not newer(os.path.join(cwd, out_c), l, exe):
        return
    r = subprocess.run([exe, l], cwd=cwd, stderr=subprocess.PIPE, text=True)
    if r.returncode:
        raise SystemExit("flex %s failed:\n%s" % (l, r.stderr))
    os.replace(os.path.join(cwd, "lex.yy.c"), os.path.join(cwd, out_c))


# --- binutils ---------------------------------------------------------------------------------------------

def prepare_source():
    if not os.path.isdir(BUSRC):
        raise SystemExit("extract binutils-%s.tar.bz2 into %s" % (VERSION, SRCROOT))
    if not os.path.isdir(RHSRC):
        print("copying binutils-%s to %s" % (VERSION, os.path.relpath(RHSRC, TC)))
        shutil.copytree(BUSRC, RHSRC, symlinks=False,
                        ignore=shutil.ignore_patterns("testsuite"))
    apply_patches(RHSRC, PATCHES, RHPKG)


def configure():
    tcbin = os.path.join(TC, "bin")
    hostcc, hostld = sh_path(os.path.join(tcbin, "hostcc")), sh_path(os.path.join(tcbin, "hostld"))
    if not os.path.exists(os.path.join(tcbin, "hostcc")) or not os.path.exists(os.path.join(tcbin, "hostld")):
        raise SystemExit("run tools/gcc295/build.py first (toolchain/bin/hostcc, hostld)")
    for name in ("libiberty", "bfd", "ld"):
        d = os.path.join(RH, name)
        if os.path.exists(os.path.join(d, "Makefile")):
            continue
        os.makedirs(d, exist_ok=True)
        print("configuring binutils-%s %s" % (RELEASE, name))
        script = sh_path(os.path.join(RHSRC, name, "configure"))
        # ld's parser and lexer are generated here, with the flex and bison built above
        env = dict(os.environ, CC=hostcc, LD=hostld, CFLAGS="-O1 -g0", LEX="true", YACC="true",
                   ac_cv_prog_lex_root="lex.yy", ac_cv_prog_lex_yytext_pointer="no")
        with open(os.path.join(d, "configure.log"), "w") as log:
            r = subprocess.run(["bash", script, "--build=i386-pc-mingw32", "--host=i386-pc-mingw32",
                                "--target=" + TARGET, "--disable-nls", "--disable-shared"],
                               cwd=d, env=env, stdout=log, stderr=subprocess.STDOUT)
        if r.returncode:
            raise SystemExit("configure binutils-%s/%s failed, see %s/configure.log" % (RELEASE, name, d))


def build_libiberty():
    d = os.path.join(RH, "libiberty")
    mk = os.path.join(d, "Makefile")
    objs = make_var(mk, "REQUIRED_OFILES") + make_var(mk, "LIBOBJS")
    objs = [o for o in objs if o.endswith(".o")]
    isrc = os.path.join(RHSRC, "libiberty")
    flags = ["-DHAVE_CONFIG_H", "-I.", "-I" + isrc, "-I" + os.path.join(RHSRC, "include")]
    # configure finds msvcrt's sys_errlist, but mingw's stdlib.h makes it a macro for a function call, which
    # strerror.c's `extern char *sys_errlist[]` can't follow: a copy builds its own table, as without one
    sed_copy(os.path.join(isrc, "strerror.c"), os.path.join(d, "strerror.c"),
             ('#include "config.h"\n', '#include "config.h"\n#undef HAVE_SYS_ERRLIST\n#undef HAVE_SYS_NERR\n'),
             ("#ifndef HAVE_SYS_ERRLIST\n\nstatic int sys_nerr;",
              "#undef sys_nerr\n#undef sys_errlist\n#ifndef HAVE_SYS_ERRLIST\n\nstatic int sys_nerr;"))
    compile_many([(os.path.join(d if o == "strerror.o" else isrc, o[:-2] + ".c"), o, flags) for o in objs], d)
    lib = os.path.join(d, "libiberty.a")
    if newer(lib, *[os.path.join(d, o) for o in objs]):
        if os.path.exists(lib):
            os.remove(lib)
        run([ZIG, "ar", "rcs", "libiberty.a"] + objs, d)
    return lib


def sed_copy(src, dst, *pairs):
    """A copy of SRC at DST with each (old, new) replaced everywhere (each old must be there)."""
    t = open(src, encoding="latin1").read()
    for old, new in pairs:
        assert old in t, (src, old)
        t = t.replace(old, new)
    if not os.path.exists(dst) or open(dst, encoding="latin1").read() != t:
        open(dst, "w", encoding="latin1", newline="\n").write(t)


def build_bfd():
    bsrc, bbld = os.path.join(RHSRC, "bfd"), os.path.join(RH, "bfd")
    inc = os.path.join(RHSRC, "include")
    mk = os.path.join(bbld, "Makefile")
    # generated headers: bfd.h (stmp-bfd-h: configure's bfd-in3.h), targmatch.h, elf32-target.h
    if newer(os.path.join(bbld, "bfd.h"), os.path.join(bbld, "bfd-in3.h")):
        shutil.copyfile(os.path.join(bbld, "bfd-in3.h"), os.path.join(bbld, "bfd.h"))
    if newer(os.path.join(bbld, "targmatch.h"), os.path.join(bsrc, "config.bfd")):
        with open(os.path.join(bbld, "targmatch.h"), "w", newline="\n") as out:
            run(["sed", "-f", fwd(os.path.join(bsrc, "targmatch.sed")), fwd(os.path.join(bsrc, "config.bfd"))],
                bbld, stdout=out)
    sed_copy(os.path.join(bsrc, "elfxx-target.h"), os.path.join(bbld, "elf32-target.h"), ("NN", "32"))
    if os.path.exists(os.path.join(bsrc, "peXXigen.c")):
        sed_copy(os.path.join(bsrc, "peXXigen.c"), os.path.join(bbld, "peigen.c"), ("XX", "pe"))

    tdefaults = make_var(mk, "TDEFAULTS")
    tdefaults = " ".join(tdefaults).replace("'", "").split()
    bflags = ["-DHAVE_CONFIG_H", "-DUSE_BINARY_FOPEN", "-D_GNU_SOURCE", "-I.", "-I" + bsrc, "-I" + inc]
    objs = [o.replace(".lo", ".o") for o in make_var(mk, "BFD_LIBS") + make_var(mk, "BFD_BACKENDS")
            + make_var(mk, "BFD_MACHINES")]
    objs = [o for o in objs if o.endswith(".o")]

    def src(o):
        g = os.path.join(bbld, o[:-2] + ".c")
        return g if o in ("peigen.o",) else os.path.join(bsrc, o[:-2] + ".c")

    compile_many([(src(o), o, bflags + (tdefaults if o in ("targets.o", "archures.o") else [])) for o in objs], bbld)
    lib = os.path.join(bbld, "libbfd.a")
    if newer(lib, *[os.path.join(bbld, o) for o in objs]):
        if os.path.exists(lib):
            os.remove(lib)
        run([ZIG, "ar", "rcs", "libbfd.a"] + objs, bbld)
    return lib


def build_ld(libbfd, libiberty, flex_exe, bison_exe):
    src, bld = os.path.join(RHSRC, "ld"), os.path.join(RH, "ld")
    bbld, bsrc = os.path.join(RH, "bfd"), os.path.join(RHSRC, "bfd")
    inc = os.path.join(RHSRC, "include")
    mk = os.path.join(bld, "Makefile")
    emuls = [o for o in make_var(mk, "EMULATION_OFILES")]
    extra = [o for o in make_var(mk, "EMUL_EXTRA_OFILES")]
    emul = make_var(mk, "EMUL")[0]
    libpath = " ".join(make_var(mk, "EMULATION_LIBPATH"))
    native = " ".join(make_var(mk, "NATIVE_LIB_DIRS"))
    stringify = make_var(mk, "STRINGIFY")[0]
    tdirs = {}
    if os.path.exists(os.path.join(bld, "tdirs")):
        for line in open(os.path.join(bld, "tdirs")):
            if "=" in line:
                k, v = line.strip().split("=", 1)
                tdirs[k] = v
    shutil.copyfile(os.path.join(src, "emultempl", stringify), os.path.join(bld, "stringify.sed"))

    # ldgram.c/ldgram.h and ldlex.c, from Red Hat's bison and flex
    bison(bison_exe, fwd(os.path.join(src, "ldgram.y")), "ldgram.c", "ldgram.h", bld)
    flex(flex_exe, fwd(os.path.join(src, "ldlex.l")), "ldlex.c", bld)

    # the emulations (their scripts go in ldscripts/, and are compiled in for EMULATION_LIBPATH's) and their list
    sh_src = sh_path(src)
    for o in emuls:
        name = o[1:-2]
        params = os.path.join(src, "emulparams", name + ".sh")
        if newer(os.path.join(bld, "e%s.c" % name), params, os.path.join(src, "emultempl", "elf32.em"),
                 os.path.join(src, "genscripts.sh"), mk):
            # 2.10's genscripts.sh takes exec_prefix after libdir; 2.9.5's doesn't
            prefix = ["/usr/local"] if RELEASE != "rh62" else []
            run(["bash", sh_src + "/genscripts.sh", sh_src, "/usr/local/lib"] + prefix + ["i386-pc-mingw32",
                 TARGET, TARGET, libpath, native, name, tdirs.get("tdir_" + name, "")], bld)
        if os.path.exists(os.path.join(src, "emulparams", name + ".sh")) and "elf" in name:
            B.host_stat_fix(os.path.join(bld, "e%s.c" % name))
    lst = ["/* This file is automatically generated.  DO NOT EDIT! */\n"]
    lst += ["extern ld_emulation_xfer_type ld_%s_emulation;\n" % o[1:-2] for o in emuls]
    lst.append("\n#define EMULATION_LIST \\\n")
    lst += ["  &ld_%s_emulation, \\\n" % o[1:-2] for o in emuls]
    lst.append("  0\n")
    t = "".join(lst)
    p = os.path.join(bld, "ldemul-list.h")
    if not os.path.exists(p) or open(p).read() != t:
        open(p, "w", newline="\n").write(t)

    objs = [n + ".o" for n in "ldgram ldlex lexsup ldlang mri ldctor ldmain ldwrite ldexp ldemul ldver ldmisc ldfile ldcref".split()]
    objs += emuls + extra
    flags = ["-DHAVE_CONFIG_H", "-DUSE_BINARY_FOPEN", "-D_GNU_SOURCE", "-I.", "-I" + src, "-I" + bbld, "-I" + bsrc,
             "-I" + inc, '-DLOCALEDIR="/usr/local/share/locale"']
    special = {"ldmain.o": ['-DDEFAULT_EMULATION="%s"' % emul, '-DSCRIPTDIR="%s"' % fwd(LIBDIR),
                            '-DTARGET="%s"' % TARGET]}

    def ld_src(o):
        name = o[:-2] + ".c"
        return os.path.join(bld, name) if os.path.exists(os.path.join(bld, name)) else os.path.join(src, name)

    compile_many([(ld_src(o), o, flags + special.get(o, [])) for o in objs], bld)
    link("ld-new.exe", objs, bld, [libbfd, libiberty])
    return os.path.join(bld, "ld-new.exe"), emul, [o[1:-2] for o in emuls]


def install(ld):
    os.makedirs(os.path.dirname(LDEXE), exist_ok=True)
    shutil.copy2(ld, LDEXE)
    scripts = os.path.join(LIBDIR, "ldscripts")
    if os.path.isdir(scripts):
        shutil.rmtree(scripts)
    shutil.copytree(os.path.join(RH, "ld", "ldscripts"), scripts)
    print("installed", LDEXE, "and", scripts)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-j", type=int, default=B.JOBS)
    ap.add_argument("--version", choices=sorted(RELEASES), default="rh71", help="which Red Hat's binutils")
    a = ap.parse_args()
    B.JOBS = a.j
    select(a.version)
    for p in [RHPKG, BUSRC, BISONTGZ, FLEXTGZ] + [os.path.join(RHPKG, p) for p, l, s in PATCHES] \
            + [os.path.join(FLEXPKG, p) for p, l, s in FLEX_PATCHES]:
        if not os.path.exists(p):
            raise SystemExit("missing " + p)
    bison_exe = build_bison()
    flex_exe = build_flex(bison_exe)
    prepare_source()
    configure()
    libiberty = build_libiberty()
    libbfd = build_bfd()
    ld, emul, emuls = build_ld(libbfd, libiberty, flex_exe, bison_exe)
    print("ld %s: emulations %s, default %s" % (VERSION, " ".join(emuls), emul))
    install(ld)


if __name__ == "__main__":
    main()
