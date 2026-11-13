"""Build GCC 2.95.2 (C and C++) as a Windows-hosted cross compiler for i686-pc-linux-gnu.

Retail cod_lnxded and game.mp.i386.so were compiled with "GCC: (GNU) 2.95.2 19991024
(release)". This rebuilds that compiler from the FSF sources so the game can be compiled
with it on Windows, without make: Python drives zig's clang (32-bit MinGW, x87 FPU, like
the original i386 Linux host).

Layout (all under toolchain/, which git ignores):
  dl/      gcc-core-2.95.2.tar.gz, gcc-g++-2.95.2.tar.gz   (ftp.gnu.org/gnu/gcc/gcc-2.95.2/)
  src/     gcc-2.95.2/                                      (both tarballs extracted)
  build/   libiberty/, gcc/                                 (configure + objects)
  gcc295/  bin/i686-pc-linux-gnu-gcc.exe, lib/gcc-lib/i686-pc-linux-gnu/2.95.2/{cpp,cc1,cc1plus}.exe

Usage: python tools/gcc295/build.py [-j N]
Configure runs under Git Bash's sh the first time (needs bash on PATH).
"""
import argparse
import concurrent.futures as cf
import os
import re
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TC = os.path.join(REPO, "toolchain")
SRC = os.path.join(TC, "src", "gcc-2.95.2")
GSRC = os.path.join(SRC, "gcc")
BLD = os.path.join(TC, "build")
LIBIB = os.path.join(BLD, "libiberty")
GBLD = os.path.join(BLD, "gcc")
PREFIX = os.path.join(TC, "gcc295").replace("\\", "/")
TARGET = "i686-pc-linux-gnu"
VERSION = "2.95.2"
LIBSUBDIR = "%s/lib/gcc-lib/%s/%s" % (PREFIX, TARGET, VERSION)
TOOLDIR = "%s/%s" % (PREFIX, TARGET)


def zig_exe():
    import ziglang
    return os.path.join(os.path.dirname(ziglang.__file__), "zig.exe")


ZIG = zig_exe()
# Keep in sync with toolchain/bin/hostcc (used by configure).
HOSTCFLAGS = [
    "-target", "x86-windows-gnu", "-mcpu=pentiumpro", "-fno-sanitize=all", "-std=gnu89",
    "-fno-strict-aliasing", "-fwrapv", "-fno-delete-null-pointer-checks", "-fcommon",
    "-Wno-error", "-Wno-implicit-function-declaration", "-Wno-implicit-int",
    "-Wno-int-conversion", "-Wno-incompatible-pointer-types", "-Wno-return-type", "-w",
    "-O1", "-g0",
]
HOSTCC_SH = """#!/bin/sh
# Host C compiler for configuring GCC 2.95.2 (written by tools/gcc295/build.py).
exec "%s" cc %s "$@"
"""

# GNU as of the period (binutils 2.9.x) has these; configure cannot test for them here.
GAS_FEATURES = """
/* tools/gcc295/build.py: features of the original host's GNU as (binutils 2.9.1); it has
   no filds/fists mnemonics */
#define HAVE_GAS_BALIGN_AND_P2ALIGN 1
#define HAVE_GAS_MAX_SKIP_P2ALIGN 1
#define HAVE_GAS_SUBSECTION_ORDERING 1
"""

JOBS = os.cpu_count() or 4


def run(cmd, cwd, stdout=None):
    r = subprocess.run(cmd, cwd=cwd, stdout=stdout, stderr=subprocess.PIPE, text=True)
    if r.returncode != 0:
        sys.stderr.write("FAILED in %s:\n  %s\n%s\n" % (cwd, " ".join(cmd), r.stderr))
        raise SystemExit(1)
    return r


def newer(target, *deps):
    if not os.path.exists(target):
        return True
    t = os.path.getmtime(target)
    return any(os.path.getmtime(d) > t for d in deps if os.path.exists(d))


def compile_many(jobs, cwd):
    """jobs: list of (src, obj, extra_flags)."""
    todo = [j for j in jobs if newer(os.path.join(cwd, j[1]), j[0])]
    if not todo:
        return
    print("  compiling %d files in %s" % (len(todo), os.path.relpath(cwd, TC)))

    def one(j):
        src, obj, extra = j
        r = subprocess.run([ZIG, "cc"] + HOSTCFLAGS + extra + ["-c", src, "-o", obj],
                           cwd=cwd, stderr=subprocess.PIPE, text=True)
        return j, r

    with cf.ThreadPoolExecutor(JOBS) as ex:
        for (src, obj, extra), r in ex.map(one, todo):
            if r.returncode != 0:
                sys.stderr.write("FAILED: %s\n%s\n" % (src, r.stderr))
                raise SystemExit(1)


def link(out, objs, cwd, libs=()):
    full = [os.path.join(cwd, o) for o in objs]
    if newer(os.path.join(cwd, out), *full):
        run([ZIG, "cc"] + HOSTCFLAGS + ["-o", out] + list(objs) + list(libs), cwd)


def configure():
    os.makedirs(os.path.join(TC, "bin"), exist_ok=True)
    hostcc = os.path.join(TC, "bin", "hostcc")
    zig_sh = "/" + ZIG[0].lower() + ZIG[2:].replace("\\", "/")
    with open(hostcc, "w", newline="\n") as f:
        f.write(HOSTCC_SH % (zig_sh, " ".join(HOSTCFLAGS[:-2])))
    sh_hostcc = "/" + hostcc[0].lower() + hostcc[2:].replace("\\", "/")
    triplets = ["--build=i386-pc-mingw32", "--host=i386-pc-mingw32", "--target=" + TARGET]
    for name, extra in (("libiberty", []),
                        ("gcc", ["--prefix=" + PREFIX, "--with-gnu-as", "--with-gnu-ld",
                                 "--enable-languages=c,c++", "--disable-nls"])):
        d = os.path.join(BLD, name)
        if os.path.exists(os.path.join(d, "Makefile")):
            continue
        os.makedirs(d, exist_ok=True)
        print("configuring", name)
        script = os.path.join(SRC, name, "configure").replace("\\", "/")
        env = dict(os.environ, CC=sh_hostcc, CFLAGS="-O1 -g0")
        with open(os.path.join(d, "configure.log"), "w") as log:
            r = subprocess.run(["bash", script] + triplets + extra, cwd=d, env=env,
                               stdout=log, stderr=subprocess.STDOUT)
        if r.returncode:
            raise SystemExit("configure %s failed, see %s/configure.log" % (name, d))


def make_var(makefile, name):
    text = re.sub(r"\\[ \t]*\r?\n", " ", open(makefile).read())
    m = re.search(r"^%s[ \t]*=(.*)$" % re.escape(name), text, re.M)
    return m.group(1).split() if m else []


def build_libiberty():
    objs = make_var(os.path.join(LIBIB, "Makefile"), "REQUIRED_OFILES")
    objs += make_var(os.path.join(LIBIB, "Makefile"), "LIBOBJS")
    isrc = os.path.join(SRC, "libiberty")
    flags = ["-DHAVE_CONFIG_H", "-I.", "-I" + isrc, "-I" + os.path.join(SRC, "include")]
    compile_many([(os.path.join(isrc, o[:-2] + ".c"), o, flags) for o in objs], LIBIB)
    lib = os.path.join(LIBIB, "libiberty.a")
    if newer(lib, *[os.path.join(LIBIB, o) for o in objs]):
        if os.path.exists(lib):
            os.remove(lib)
        run([ZIG, "ar", "rcs", "libiberty.a"] + objs, LIBIB)
    return lib


def gcc_flags(extra=()):
    return ["-DIN_GCC", "-DCROSS_COMPILE", "-DHAVE_CONFIG_H", "-I.", "-I" + GSRC,
            "-I" + os.path.join(GSRC, "config"), "-I" + os.path.join(SRC, "include")] + list(extra)


def gsrc(o):
    return os.path.join(GSRC, o[:-2] + ".c")


# Retail's cc1 was built by GCC on i386 Linux, which evaluates a call's arguments last to first
# (PUSH_ARGS_REVERSED). zig's clang goes first to last. Where two or more arguments emit insns or
# create pseudos, that order shows in the output: expr.c's inline strcmp expanding arg2's address
# first is what gives Sys_ParseArgs retail's registers. These copies spell out the original
# host's order at every such call in the back end (found by scanning for calls with two or more
# argument calls that may emit; most of the others can't emit, but all are patched alike).
ARG_ORDER = {
    "expr.c": [
        ("""		  htem = expand_mult_highpart_adjust (innermode,
						      gen_highpart (innermode, temp),
						      op0, op1,
						      gen_highpart (innermode, temp),
						      unsignedp);
""", """		  {
		    rtx h2_ = gen_highpart (innermode, temp);
		    rtx h1_ = gen_highpart (innermode, temp);
		    htem = expand_mult_highpart_adjust (innermode, h1_, op0, op1, h2_,
							unsignedp);
		  }
"""),
        ("""  emit_move_insn (validize_mem
		  (gen_rtx_MEM (Pmode,
				plus_constant (buf_addr,
					       GET_MODE_SIZE (Pmode)))),
		  force_reg (Pmode, gen_rtx_LABEL_REF (Pmode, lab1)));
""", """  {
    rtx y_ = force_reg (Pmode, gen_rtx_LABEL_REF (Pmode, lab1));
    rtx x_ = validize_mem (gen_rtx_MEM (Pmode,
					plus_constant (buf_addr,
						       GET_MODE_SIZE (Pmode))));
    emit_move_insn (x_, y_);
  }
"""),
        ("""	emit_insn (gen_cmpstrsi (result, get_memory_rtx (arg1),
				 get_memory_rtx (arg2),
				 expand_expr (len, NULL_RTX, VOIDmode, 0),
				 GEN_INT (MIN (arg1_align, arg2_align))));
""", """	{
	  rtx l_ = expand_expr (len, NULL_RTX, VOIDmode, 0);
	  rtx m2_ = get_memory_rtx (arg2);
	  rtx m1_ = get_memory_rtx (arg1);
	  emit_insn (gen_cmpstrsi (result, m1_, m2_, l_,
				   GEN_INT (MIN (arg1_align, arg2_align))));
	}
"""),
        ("""  emit_move_insn (change_address (registers, Pmode, XEXP (registers, 0)),
		  copy_to_reg (virtual_incoming_args_rtx));
""", """  {
    rtx y_ = copy_to_reg (virtual_incoming_args_rtx);
    emit_move_insn (change_address (registers, Pmode, XEXP (registers, 0)), y_);
  }
"""),
        ("""      emit_move_insn (change_address (registers, Pmode,
				      plus_constant (XEXP (registers, 0),
						     size)),
		      copy_to_reg (struct_value_incoming_rtx));
""", """      {
	rtx y_ = copy_to_reg (struct_value_incoming_rtx);
	emit_move_insn (change_address (registers, Pmode,
					plus_constant (XEXP (registers, 0),
						       size)), y_);
      }
"""),
    ],
    "function.c": [
        ("""		  push_to_sequence (conversion_insns);
		  emit_move_insn (validize_mem (stack_parm),
				  validize_mem (entry_parm));
""", """		  push_to_sequence (conversion_insns);
		  {
		    rtx y_ = validize_mem (entry_parm);
		    emit_move_insn (validize_mem (stack_parm), y_);
		  }
"""),
        ("""	      else
		emit_move_insn (validize_mem (stack_parm),
				validize_mem (entry_parm));
""", """	      else
		{
		  rtx y_ = validize_mem (entry_parm);
		  emit_move_insn (validize_mem (stack_parm), y_);
		}
"""),
    ],
    "integrate.c": [
        ("""	return gen_rtx_CALL (GET_MODE (orig),
			     gen_rtx_MEM (GET_MODE (XEXP (orig, 0)),
					  copy_rtx_and_substitute (XEXP (XEXP (orig, 0), 0), map)),
			copy_rtx_and_substitute (XEXP (orig, 1), map));
""", """	{
	  rtx a1_ = copy_rtx_and_substitute (XEXP (orig, 1), map);
	  rtx a0_ = gen_rtx_MEM (GET_MODE (XEXP (orig, 0)),
				 copy_rtx_and_substitute (XEXP (XEXP (orig, 0), 0), map));
	  return gen_rtx_CALL (GET_MODE (orig), a0_, a1_);
	}
"""),
    ],
    "optabs.c": [
        ("""	      if (expand_twoval_binop (binoptab,
				       convert_modes (wider_mode, mode, op0,
						      unsignedp),
				       convert_modes (wider_mode, mode, op1,
						      unsignedp),
				       t0, t1, unsignedp))
""", """	      rtx w1_ = convert_modes (wider_mode, mode, op1, unsignedp);
	      rtx w0_ = convert_modes (wider_mode, mode, op0, unsignedp);

	      if (expand_twoval_binop (binoptab, w0_, w1_, t0, t1, unsignedp))
"""),
    ],
}


def arg_order_source(name):
    """The back end source NAME with ARG_ORDER's calls in the original host's order, as a
    copy in GBLD/argorder/ (quoted includes all resolve through -I, as in the source dir)."""
    src = gsrc(name[:-2] + ".o")
    t = open(src, encoding="latin1", newline="").read()
    for old, new in ARG_ORDER[name]:
        assert t.count(old) == 1, (name, old[:60])
        t = t.replace(old, new)
    d = os.path.join(GBLD, "argorder")
    os.makedirs(d, exist_ok=True)
    out = os.path.join(d, name)
    if not os.path.exists(out) or open(out, encoding="latin1", newline="").read() != t:
        open(out, "w", encoding="latin1", newline="").write(t)
    return out


def build_gcc(libiberty):
    mk = os.path.join(GBLD, "Makefile")
    os.chdir(GBLD)

    # auto-host.h: the gas features configure could not detect
    ah = os.path.join(GBLD, "auto-host.h")
    s = open(ah).read()
    if "tools/gcc295/build.py" in s:
        s = s[:s.index("\n/* tools/gcc295/build.py")]
    if GAS_FEATURES not in s:
        open(ah, "w").write(s + GAS_FEATURES)

    md = os.path.join(GSRC, "config", "i386", "i386.md")
    libs = ["obstack.o", libiberty]
    F = gcc_flags()

    # generator support objects + gengenrtl (rtl.h includes genrtl.h)
    compile_many([(os.path.join(SRC, "libiberty", "obstack.c"), "obstack.o", F),
                  (gsrc("gengenrtl.o"), "gengenrtl.o", F)], GBLD)
    link("gengenrtl.exe", ["gengenrtl.o"], GBLD, libs)
    if newer("genrtl.c", "gengenrtl.exe"):
        run(["./gengenrtl.exe", "genrtl.h", "genrtl.c"], GBLD)

    compile_many([(gsrc("gencheck.o"), "gencheck.o", F)], GBLD)
    link("gencheck.exe", ["gencheck.o"], GBLD, libs)
    if newer("tree-check.h", "gencheck.exe"):
        with open("tree-check.h", "w") as out:
            run(["./gencheck.exe"], GBLD, stdout=out)

    host_rtl = ["rtl.o", "bitmap.o", "print-rtl.o"]
    compile_many([(gsrc(o), o, F) for o in host_rtl + ["rtlanal.o"]], GBLD)

    def gen(name, outfile, extra_objs=()):
        compile_many([(gsrc(name + ".o"), name + ".o", F)], GBLD)
        link(name + ".exe", [name + ".o"] + host_rtl + list(extra_objs), GBLD, libs)
        if newer(outfile, name + ".exe", md):
            with open(outfile + ".tmp", "w") as out:
                run(["./%s.exe" % name, md], GBLD, stdout=out)
            os.replace(outfile + ".tmp", outfile)

    gen("genconfig", "insn-config.h")
    gen("genflags", "insn-flags.h")
    gen("gencodes", "insn-codes.h")
    gen("genattr", "insn-attr.h")
    gen("genemit", "insn-emit.c")
    gen("genrecog", "insn-recog.c")
    gen("genopinit", "insn-opinit.c")
    gen("genextract", "insn-extract.c")
    gen("genpeep", "insn-peep.c")
    gen("genattrtab", "insn-attrtab.c", ["rtlanal.o"])
    gen("genoutput", "insn-output.c")

    if newer("multilib.h", mk):
        with open("multilib.h", "w", newline="\n") as out:
            run(["bash", os.path.join(GSRC, "genmultilib").replace("\\", "/"),
                 "", "", "", "", ""], GBLD, stdout=out)

    # cc1
    objs = make_var(mk, "OBJS")
    objs = [o.replace("$(SCHED_PREFIX)", "").replace("$(out_object_file)", "i386.o")
            for o in objs if o != "$(EXTRA_OBJS)"]
    c_objs = ["c-parse.o", "c-lang.o"] + make_var(mk, "C_AND_OBJC_OBJS")
    special = {
        "toplev.o": ['-DTARGET_NAME="%s"' % TARGET],
        "intl.o": ['-DLOCALEDIR="%s/share/locale"' % PREFIX],
        "prefix.o": ['-DPREFIX="%s"' % PREFIX],
        "gcc.o": ['-DSTANDARD_STARTFILE_PREFIX="%s/lib/"' % PREFIX,
                  '-DSTANDARD_EXEC_PREFIX="%s/lib/gcc-lib/"' % PREFIX,
                  '-DDEFAULT_TARGET_VERSION="%s"' % VERSION,
                  '-DDEFAULT_TARGET_MACHINE="%s"' % TARGET,
                  '-DTOOLDIR_BASE_PREFIX="%s/"' % PREFIX],
    }
    inc_defs = ['-DGCC_INCLUDE_DIR="%s/include"' % LIBSUBDIR,
                '-DGPLUSPLUS_INCLUDE_DIR="%s/include/g++-3"' % PREFIX,
                '-DLOCAL_INCLUDE_DIR="%s/include"' % PREFIX,
                '-DCROSS_INCLUDE_DIR="%s/sys-include"' % TOOLDIR,
                '-DTOOL_INCLUDE_DIR="%s/include"' % TOOLDIR]
    special["cccp.o"] = inc_defs

    def src_of(o):
        if o.startswith("insn-") or o == "genrtl.o":
            return os.path.join(GBLD, o[:-2] + ".c")
        if o == "i386.o":
            return os.path.join(GSRC, "config", "i386", "i386.c")
        if o == "splay-tree.o":
            return os.path.join(SRC, "libiberty", "splay-tree.c")
        if o[:-2] + ".c" in ARG_ORDER:
            return arg_order_source(o[:-2] + ".c")
        return gsrc(o)

    drv = ["gcc.o", "gccspec.o", "cccp.o", "cexp.o", "mbchar.o", "prefix.o", "intl.o", "version.o"]
    allo = sorted(set(objs + c_objs + drv))
    compile_many([(src_of(o), o, gcc_flags(special.get(o, []))) for o in allo], GBLD)
    link("cc1.exe", objs + c_objs, GBLD, libs)
    link("cpp.exe", ["cccp.o", "cexp.o", "intl.o", "prefix.o", "version.o", "mbchar.o"], GBLD, libs)
    link("xgcc.exe", ["gcc.o", "gccspec.o", "intl.o", "prefix.o", "version.o"], GBLD,
         libs + ["-ladvapi32"])

    # cc1plus
    cpb = os.path.join(GBLD, "cp")
    cps = os.path.join(GSRC, "cp")
    cxx = make_var(os.path.join(cpb, "Makefile"), "CXX_OBJS")
    # -fno-optimize-sibling-calls: clang's tail call from decl.c's K&R bad_specifiers into the
    # variadic cp_error_at breaks grokdeclarator, and every destructor then fails to parse
    # ("`' as declarator"). Turning it off for that one function is enough; it's off for the
    # whole front end, which needs none of it.
    cpflags = ["-DIN_GCC", "-DCROSS_COMPILE", "-DHAVE_CONFIG_H", "-I.", "-I..", "-I" + cps,
               "-I" + GSRC, "-I" + os.path.join(GSRC, "config"), "-I" + os.path.join(SRC, "include"),
               "-fno-optimize-sibling-calls"]
    # build_x_typeid reads `nonnull` uninitialised when fixed_type_or_null doesn't set it (typeid of
    # *this). The original host compiler's stack gave 0, so typeid( *this ) tests this for null:
    # retail's exception::what does. clang may assume anything, and drops the test. A copy of rtti.c
    # with it initialised to 0 does what the original did.
    t = open(os.path.join(cps, "rtti.c"), encoding="latin1").read()
    old = "  tree cond = NULL_TREE;\n  tree type;\n  int nonnull;\n"
    assert t.count(old) == 1
    patched = os.path.join(cpb, "rtti.c")
    t = t.replace(old, "  tree cond = NULL_TREE;\n  tree type;\n  int nonnull = 0;\n")
    if not os.path.exists(patched) or open(patched, encoding="latin1").read() != t:
        open(patched, "w", encoding="latin1", newline="\n").write(t)
    compile_many([(patched if o == "rtti.o" else os.path.join(cps, o[:-2] + ".c"), o, cpflags)
                  for o in cxx + ["g++spec.o"]], cpb)
    link("cc1plus.exe", [os.path.join(GBLD, o) for o in objs + ["c-common.o", "c-pragma.o"]]
         + [os.path.join(cpb, o) for o in cxx], GBLD, libs)
    link("g++.exe", ["gcc.o", os.path.join("cp", "g++spec.o"), "intl.o", "prefix.o", "version.o"],
         GBLD, libs + ["-ladvapi32"])


BINSRC = os.path.join(TC, "src", "binutils-2.9.1")
BINBLD = os.path.join(BLD, "binutils")


def configure_binutils():
    """bfd, gas and ld from binutils-2.9.1 (Red Hat 6.0 shipped 2.9.1.0.23). libiberty is GCC's."""
    hostcc = "/" + os.path.join(TC, "bin", "hostcc")[0].lower() + os.path.join(TC, "bin", "hostcc")[2:].replace("\\", "/")
    hostld = os.path.join(TC, "bin", "hostld")
    zig_sh = "/" + ZIG[0].lower() + ZIG[2:].replace("\\", "/")
    with open(hostld, "w", newline="\n") as f:
        f.write('#!/bin/sh\nexec "%s" ld.lld "$@"\n' % zig_sh)  # configure only checks it exists
    sh_hostld = hostcc[:-len("hostcc")] + "hostld"
    for name in ("bfd", "gas", "ld"):
        d = os.path.join(BINBLD, name)
        if os.path.exists(os.path.join(d, "Makefile")):
            continue
        os.makedirs(d, exist_ok=True)
        print("configuring binutils", name)
        script = os.path.join(BINSRC, name, "configure").replace("\\", "/")
        # configure insists on lex: i386 gas doesn't use it, and ld ships ldlex.c
        env = dict(os.environ, CC=hostcc, LD=sh_hostld, CFLAGS="-O1 -g0", LEX="true", YACC="true",
                   ac_cv_prog_lex_root="lex.yy", ac_cv_prog_lex_yytext_pointer="no")
        with open(os.path.join(d, "configure.log"), "w") as log:
            r = subprocess.run(["bash", script, "--build=i386-pc-mingw32", "--host=i386-pc-mingw32",
                                "--target=" + TARGET, "--disable-nls", "--disable-shared"],
                               cwd=d, env=env, stdout=log, stderr=subprocess.STDOUT)
        if r.returncode:
            raise SystemExit("configure binutils/%s failed, see %s/configure.log" % (name, d))


def build_gas(libiberty):
    bsrc, bbld = os.path.join(BINSRC, "bfd"), os.path.join(BINBLD, "bfd")
    gsrc_, gbld = os.path.join(BINSRC, "gas"), os.path.join(BINBLD, "gas")
    inc = os.path.join(BINSRC, "include")
    mk = os.path.join(bbld, "Makefile")
    # generated headers: bfd.h (configure's bfd-in3.h), targmatch.h, elf32-target.h
    shutil.copyfile(os.path.join(bbld, "bfd-in3.h"), os.path.join(bbld, "bfd.h"))
    if newer(os.path.join(bbld, "targmatch.h"), os.path.join(bsrc, "config.bfd")):
        with open(os.path.join(bbld, "targmatch.h"), "w", newline="\n") as out:
            run(["sed", "-f", os.path.join(bsrc, "targmatch.sed").replace("\\", "/"),
                 os.path.join(bsrc, "config.bfd").replace("\\", "/")], bbld, stdout=out)
    t = open(os.path.join(bsrc, "elfxx-target.h"), encoding="latin1").read()
    open(os.path.join(bbld, "elf32-target.h"), "w", encoding="latin1", newline="\n").write(t.replace("NN", "32"))

    tdefaults = make_var(mk, "TDEFAULTS")
    tdefaults = [d.replace("'", "") for d in " ".join(tdefaults).replace("' -D", "'\0-D").split("\0")]
    tdefaults = " ".join(tdefaults).split()
    # binary-mode fopen on a Windows host (bfd's fopen-bin.h)
    bflags = ["-DHAVE_CONFIG_H", "-DUSE_BINARY_FOPEN", "-D_GNU_SOURCE", "-I.", "-I" + bsrc, "-I" + inc]
    objs = [o.replace(".lo", ".o") for o in make_var(mk, "BFD_LIBS") + make_var(mk, "BFD_BACKENDS")
            + make_var(mk, "BFD_MACHINES")]
    # FSF ld only follows a weak symbol in a shared library to a strong alias. Retail's marks
    # both __curbrk and ___brk_addr, which glibc declares weak, as dynamic: Red Hat's follows
    # a weak alias too. Compile a copy of the file that does.
    for name in ("elf32.c", "elfcode.h"):
        shutil.copyfile(os.path.join(bsrc, name), os.path.join(bbld, name))
    t = open(os.path.join(bsrc, "elflink.h"), encoding="latin1").read()
    old = """	  if (h != NULL && h != hlook
	      && h->root.type == bfd_link_hash_defined
	      && h->root.u.def.section == slook"""
    assert t.count(old) == 1
    t = t.replace(old, """	  if (h != NULL && h != hlook
	      && (h->root.type == bfd_link_hash_defined
		  || h->root.type == bfd_link_hash_defweak)
	      && h->root.u.def.section == slook""")
    open(os.path.join(bbld, "elflink.h"), "w", encoding="latin1", newline="\n").write(t)
    compile_many([(os.path.join(bbld if o == "elf32.o" else bsrc, o[:-2] + ".c"), o,
                   bflags + (tdefaults if o in ("targets.o", "archures.o") else [])) for o in objs], bbld)
    lib = os.path.join(bbld, "libbfd.a")
    if newer(lib, *[os.path.join(bbld, o) for o in objs]):
        if os.path.exists(lib):
            os.remove(lib)
        run([ZIG, "ar", "rcs", "libbfd.a"] + objs, bbld)

    # tc-i386.h declares an array of struct relax_type before as.h defines the struct; old
    # GCC accepted that, clang doesn't. targ-cpu.h includes "tc-i386.h", which is looked up
    # beside it first, so a patched copy in the build directory takes over: it declares the
    # table where write.c uses it, after the struct is complete.
    t = open(os.path.join(gsrc_, "config", "tc-i386.h"), encoding="latin1").read()
    old = "extern const struct relax_type md_relax_table[];\n#define TC_GENERIC_RELAX_TABLE md_relax_table\n"
    assert old in t
    t = t.replace(old, "#define TC_GENERIC_RELAX_TABLE \\\n"
                       "  ({ extern const struct relax_type md_relax_table[]; md_relax_table; })\n")
    # tc-i386.c defines it static; nothing else uses it
    t = t.replace("extern int flag_16bit_code;\n", "")
    open(os.path.join(gbld, "tc-i386.h"), "w", encoding="latin1", newline="\n").write(t)

    # FSF gas 2.9.1 puts a 0x66 prefix on fnstsw/fstsw %ax (the %ax operand makes it invent
    # a 'w' suffix). Retail has none: Red Hat's binutils 2.9.1.0.x fixed it. Compile a copy
    # of tc-i386.c that doesn't invent the suffix for that opcode.
    t = open(os.path.join(gsrc_, "config", "tc-i386.c"), encoding="latin1").read()
    old = "    if (!i.suffix && i.reg_operands)\n"
    assert t.count(old) == 1
    t = t.replace(old, "    if (!i.suffix && i.reg_operands && i.tm.base_opcode != 0xdfe0)\n")
    open(os.path.join(gbld, "tc-i386.c"), "w", encoding="latin1", newline="\n").write(t)

    gmk = os.path.join(gbld, "Makefile")
    gobjs = make_var(gmk, "GENERIC_OBJS") + ["tc-i386.o", "obj-elf.o", "atof-ieee.o"]
    gflags = ["-DHAVE_CONFIG_H", "-DUSE_BINARY_FOPEN", "-D_GNU_SOURCE", "-I.", "-I" + gsrc_, "-I" + bbld,
              "-I" + os.path.join(gsrc_, "config"), "-I" + inc, "-I" + BINSRC, "-I" + bsrc]

    def gas_src(o):
        if o == "tc-i386.o":
            return os.path.join(gbld, "tc-i386.c")
        if o in ("obj-elf.o", "atof-ieee.o"):
            return os.path.join(gsrc_, "config", o[:-2] + ".c")
        return os.path.join(gsrc_, o[:-2] + ".c")

    compile_many([(gas_src(o), o, gflags) for o in gobjs], gbld)
    link("as.exe", gobjs, gbld, [lib, libiberty])


HOST_STAT = """
/* tools/gcc295/build.py: Windows' stat has no inode numbers (st_ino is always 0), so to stat_needed every
   input file is the DT_NEEDED library being looked for, and no library another one needs (libc.so.6's
   ld-linux.so.2) is ever loaded. Take the file's identity from its volume serial and file index instead,
   folded into st_dev and the 16 bits of st_ino. */
#ifdef _WIN32
#include <sys/stat.h>
struct host_file_info { unsigned int attr, times[6], serial, size_hi, size_lo, links, index_hi, index_lo; };
__declspec(dllimport) void * __stdcall CreateFileA (const char *, unsigned int, unsigned int, void *, unsigned int,
                                                    unsigned int, void *);
__declspec(dllimport) int __stdcall GetFileInformationByHandle (void *, struct host_file_info *);
__declspec(dllimport) int __stdcall CloseHandle (void *);

static int
host_bfd_stat (bfd *abfd, struct stat *st)
{
  struct host_file_info fi;
  void *h;
  int r = bfd_stat (abfd, st);
  if (r != 0)
    return r;
  /* no access rights (enough to read its information), FILE_SHARE_READ | WRITE | DELETE, OPEN_EXISTING */
  h =CreateFileA (bfd_get_filename (abfd), 0, 7, NULL, 3, 0, NULL);
  if (h != (void *) -1)
    {
      if (GetFileInformationByHandle (h, &fi))
        {
          st->st_dev = fi.serial ^ (fi.index_lo >> 16) ^ ((fi.index_hi << 16) | (fi.index_hi >> 16));
          st->st_ino = fi.index_lo & 0xffff;
        }
      CloseHandle (h);
    }
  return 0;
}
#define bfd_stat host_bfd_stat
#endif
"""


def host_stat_fix(path):
    """Put HOST_STAT into a generated ld emulation (genscripts.sh's e*.c), once."""
    t = open(path, encoding="latin1").read()
    if "host_bfd_stat" in t:
        return
    old = '#include "sysdep.h"\n'
    assert old in t, path + ": no sysdep.h include"
    open(path, "w", encoding="latin1", newline="\n").write(t.replace(old, old + HOST_STAT, 1))


def build_ld(libiberty):
    src, bld = os.path.join(BINSRC, "ld"), os.path.join(BINBLD, "ld")
    bbld, bsrc = os.path.join(BINBLD, "bfd"), os.path.join(BINSRC, "bfd")
    inc = os.path.join(BINSRC, "include")
    sh_src = "/" + src[0].lower() + src[2:].replace("\\", "/")
    # what the Makefile generates: the emulation (its linker scripts go in ldscripts/) and its list
    if newer(os.path.join(bld, "eelf_i386.c"), os.path.join(src, "emultempl", "elf32.em")):
        run(["bash", sh_src + "/genscripts.sh", sh_src, "/usr/local/lib", TARGET, TARGET, TARGET,
             "elf_i386", "", "elf_i386", TARGET], bld)
    host_stat_fix(os.path.join(bld, "eelf_i386.c"))
    with open(os.path.join(bld, "ldemul-list.h"), "w", newline="\n") as f:
        f.write("extern ld_emulation_xfer_type ld_elf_i386_emulation;\n\n"
                "#define EMULATION_LIST \\\n  &ld_elf_i386_emulation, \\\n  0\n")
    objs = [n + ".o" for n in "ldgram ldlex lexsup ldlang mri ldctor ldmain ldwrite ldexp ldemul ldver ldmisc ldfile ldcref eelf_i386".split()]
    flags = ["-DHAVE_CONFIG_H", "-DUSE_BINARY_FOPEN", "-D_GNU_SOURCE", "-DYY_NO_UNISTD_H", "-I.", "-I" + src, "-I" + bbld, "-I" + bsrc, "-I" + inc,
             '-DSCRIPTDIR="ldscripts/.."', '-DBINDIR="."', '-DTOOLBINDIR="."',
             '-DDEFAULT_EMULATION="elf_i386"', '-DTARGET="%s"' % TARGET, '-DVERSION="2.9.1"', '-DPACKAGE="ld"']

    def ld_src(o):
        name = o[:-2] + ".c"
        return os.path.join(bld, name) if os.path.exists(os.path.join(bld, name)) else os.path.join(src, name)

    compile_many([(ld_src(o), o, flags) for o in objs], bld)
    link("ld.exe", objs, bld, [os.path.join(bbld, "libbfd.a"), libiberty])


NASMSRC = os.path.join(TC, "src", "nasm-0.98")
NASMBLD = os.path.join(BLD, "nasm")


def build_nasm():
    """NASM 0.98, which assembled retail's snapvector.nasm. Its generated files are in the tarball."""
    os.makedirs(NASMBLD, exist_ok=True)
    objs = [n + ".o" for n in ("nasm nasmlib float insnsa assemble labels parser outform outbin outaout outcoff "
                               "outelf outobj outas86 outrdf outrdf2 outdbg zoutieee preproc listing eval").split()]
    compile_many([(os.path.join(NASMSRC, o[:-2] + ".c"), o, ["-I" + NASMSRC]) for o in objs], NASMBLD)
    link("nasm.exe", objs, NASMBLD)


def install():
    bindir = os.path.join(PREFIX, "bin")
    lib = LIBSUBDIR
    os.makedirs(bindir, exist_ok=True)
    os.makedirs(os.path.join(lib, "include"), exist_ok=True)
    for src, dst in (("xgcc.exe", os.path.join(bindir, TARGET + "-gcc.exe")),
                     ("g++.exe", os.path.join(bindir, TARGET + "-g++.exe")),
                     ("cpp.exe", os.path.join(lib, "cpp.exe")),
                     ("cc1.exe", os.path.join(lib, "cc1.exe")),
                     ("cc1plus.exe", os.path.join(lib, "cc1plus.exe"))):
        shutil.copy2(os.path.join(GBLD, src), dst)
    gas = os.path.join(BINBLD, "gas", "as.exe")
    if os.path.exists(gas):  # the driver looks for "as" in the gcc-lib dir
        shutil.copy2(gas, os.path.join(lib, "as.exe"))
        shutil.copy2(gas, os.path.join(bindir, TARGET + "-as.exe"))
    nasm = os.path.join(NASMBLD, "nasm.exe")
    if os.path.exists(nasm):
        shutil.copy2(nasm, os.path.join(bindir, "nasm.exe"))
    ld = os.path.join(BINBLD, "ld", "ld.exe")
    if os.path.exists(ld):
        shutil.copy2(ld, os.path.join(bindir, TARGET + "-ld.exe"))
        scripts = os.path.join(PREFIX, TARGET, "lib", "ldscripts")
        if os.path.isdir(scripts):
            shutil.rmtree(scripts)
        shutil.copytree(os.path.join(BINBLD, "ld", "ldscripts"), scripts)
    # gcc's own headers (USER_H), as stmp-int-hdrs installs them
    gi = os.path.join(GSRC, "ginclude")
    for h in os.listdir(gi):
        shutil.copy2(os.path.join(gi, h), os.path.join(lib, "include", h))
    # float.h: a cross build installs config/$(FLOAT_H) (float_format=i386)
    shutil.copy2(os.path.join(GSRC, "config", "float-i386.h"), os.path.join(lib, "include", "float.h"))
    with open(os.path.join(lib, "include", "limits.h"), "wb") as out:  # xlimits.h
        for h in ("limitx.h", "glimits.h", "limity.h"):
            out.write(open(os.path.join(GSRC, h), "rb").read())
    shutil.copy2(os.path.join(GSRC, "gsyslimits.h"), os.path.join(lib, "include", "syslimits.h"))
    print("installed to", PREFIX)


def main():
    global JOBS
    ap = argparse.ArgumentParser()
    ap.add_argument("-j", type=int, default=JOBS)
    JOBS = ap.parse_args().j
    if not os.path.isdir(GSRC):
        raise SystemExit("extract gcc-core-2.95.2 and gcc-g++-2.95.2 into " + os.path.dirname(SRC))
    configure()
    libiberty = build_libiberty()
    build_gcc(libiberty)
    if os.path.isdir(BINSRC):
        configure_binutils()
        build_gas(libiberty)
        build_ld(libiberty)
    if os.path.isdir(NASMSRC):
        build_nasm()
    install()


if __name__ == "__main__":
    main()
