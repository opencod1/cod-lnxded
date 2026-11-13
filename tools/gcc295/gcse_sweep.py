"""GCSE's hash-table sizes for one engine function: log what PRE does, or sweep the sizes.

GCSE sizes its expression table as insns/2 | 1 (and the copy-propagation table as insns/4 | 1, at least 11),
counting real insns only. PRE walks the expression table bucket by bucket and gives each expression it moves a
new pseudo in that order (gcse.c's pre_delete), so the table size decides those pseudos' numbers, and with them
reload's spill slots (in pseudo order) and the allocators' tie-breaks. A function whose source has an insn more
or less than retail's (one that leaves no code) can differ only in that. This builds a cc1 whose gcse.c

  - sizes both tables as if the function $GCSE_FUNC had $GCSE_ADD more insns, and
  - with $GCSE_LOG set, prints each pseudo PRE makes in $GCSE_FUNC: its bucket, the expression's insertion index,
    its raw hash and the expression. The hash is a sum over the expression (a register adds its number), so the
    order for any other table size or register numbering can be worked out from it.

usage:
    python tools/gcc295/gcse_sweep.py FILE FUNC --log [--add N]     PRE's pseudos for FUNC in FILE
    python tools/gcc295/gcse_sweep.py FILE FUNC LO HI              match_lnxded's score for FUNC at each delta

FILE is relative to the repo (e.g. src/zlib/zlib-1.1.4/inftrees.c). The sweep swaps the installed cc1.exe for the
built one and always puts it back; the built one behaves as the stock cc1 unless GCSE_FUNC is set.
"""
import argparse
import os
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build as B
import match as M

D = os.path.join(M.OUT, "gcse_sweep")
CC1 = os.path.join(B.LIBSUBDIR, "cc1.exe")

HOOK = """
extern union tree_node *current_function_decl;
#include "tree.h"
static int
gcse_on ()
{
  static char *want; static int init;
  if (!init) { init = 1; want = getenv ("GCSE_FUNC"); }
  return want && current_function_decl && DECL_NAME (current_function_decl)
         && !strcmp (IDENTIFIER_POINTER (DECL_NAME (current_function_decl)), want);
}
static int
gcse_delta ()
{
  char *add = getenv ("GCSE_ADD");
  return add && gcse_on () ? atoi (add) : 0;
}
static unsigned int hash_expr_1 PROTO ((rtx, enum machine_mode, int *));
"""
LOG = r"""		  if (getenv ("GCSE_LOG") && gcse_on ())
		    {
		      int dnr = 0;
		      fprintf (stderr, "PRE reg %d bucket %d/%d index %d hash %u expr ", REGNO (expr->reaching_reg), i,
			       expr_hash_table_size, expr->bitmap_index, hash_expr_1 (expr->expr, GET_MODE (expr->expr), &dnr));
		      print_rtl_single (stderr, expr->expr);
		      fprintf (stderr, "@@\n");
		    }
"""


def build():
    os.makedirs(D, exist_ok=True)
    t = open(os.path.join(B.GSRC, "gcse.c"), encoding="latin1", newline="").read()
    for var, div in (("set_hash_table_size", 4), ("expr_hash_table_size", 2)):
        old = "  %s = n_insns / %d;\n" % (var, div)
        assert t.count(old) == 1, old
        log = ('  if (getenv ("GCSE_LOG") && gcse_on ())\n    fprintf (stderr, "%s: %%d insns@@", n_insns);\n'
               % var.replace("_size", ""))
        t = t.replace(old, log + "  %s = (n_insns + gcse_delta ()) / %d;\n" % (var, div))
    old = ("\t\t  if (expr->reaching_reg == NULL)\n\t\t    expr->reaching_reg\n"
           "\t\t      = gen_reg_rtx (GET_MODE (SET_DEST (set)));\n")
    assert t.count(old) == 1
    t = t.replace(old, old + LOG)
    k = t.index("\nstatic void\nalloc_set_hash_table")
    t = t[:k] + HOOK + t[k:]
    p = os.path.join(D, "gcse.c")
    open(p, "w", encoding="latin1", newline="").write(t)
    o = os.path.join(D, "gcse.o")
    r = subprocess.run([B.ZIG, "cc"] + B.HOSTCFLAGS + B.gcc_flags() + ["-c", p, "-o", o], cwd=B.GBLD,
                       capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stderr[-3000:])
    mk = os.path.join(B.GBLD, "Makefile")
    objs = B.make_var(mk, "OBJS")
    objs = [x.replace("$(SCHED_PREFIX)", "").replace("$(out_object_file)", "i386.o") for x in objs if x != "$(EXTRA_OBJS)"]
    objs += ["c-parse.o", "c-lang.o"] + B.make_var(mk, "C_AND_OBJC_OBJS")
    full = [o if x == "gcse.o" else os.path.join(B.GBLD, x) for x in objs]
    exe = os.path.join(D, "cc1.exe")
    libs = [os.path.join(B.GBLD, "obstack.o"), os.path.join(B.LIBIB, "libiberty.a")]
    r = subprocess.run([B.ZIG, "cc"] + B.HOSTCFLAGS + ["-o", exe] + full + libs, cwd=B.GBLD, capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stderr[-3000:])
    return exe


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("file")
    ap.add_argument("func")
    ap.add_argument("range", nargs="*", type=int)
    ap.add_argument("--log", action="store_true")
    ap.add_argument("--add", type=int, default=0)
    a = ap.parse_args()
    exe = build()
    if a.log:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import match_lnxded as ML
        rel = os.path.relpath(os.path.join(M.REPO, a.file), ML.SRC).replace("\\", "/")
        cmd = ([M.GCC, "-B" + D + "/"] + ML.FLAGS.split() + ML.file_flags(rel) + ["-I" + os.path.join(M.REPO, "src", "qcommon"),
               "-S", os.path.join(M.REPO, a.file), "-o", os.path.join(D, "out.s")])
        r = subprocess.run(cmd, capture_output=True, text=True,
                           env=dict(os.environ, GCSE_FUNC=a.func, GCSE_ADD=str(a.add), GCSE_LOG="1"))
        print(r.stderr.replace("\n", " ").replace("@@ ", "\n").strip())
        return
    if len(a.range) != 2:
        ap.error("give LO HI, or --log")
    backup = CC1 + ".orig"
    shutil.copy2(CC1, backup)
    try:
        shutil.copy2(exe, CC1)
        for delta in range(a.range[0], a.range[1] + 1):
            env = dict(os.environ, GCSE_FUNC=a.func, GCSE_ADD=str(delta))
            out = subprocess.run([sys.executable, os.path.join(M.REPO, "tools", "gcc295", "match_lnxded.py"), a.file,
                                  "--diff", a.func], cwd=M.REPO, capture_output=True, text=True, env=env).stdout
            n = sum(1 for l in out.splitlines() if l.startswith("   -") and not l.startswith("   ---"))
            head = next((l for l in out.splitlines() if l.startswith("== ")), "matches")
            print("%+4d %4d %s" % (delta, n, head), flush=True)
    finally:
        shutil.copy2(backup, CC1)
        os.remove(backup)


if __name__ == "__main__":
    main()
