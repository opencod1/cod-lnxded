"""Compare each engine file's function layout with retail cod_lnxded's: which functions GCC writes where they
are defined and which it defers to the end of the file, and where either is out of retail's order.

GCC 2.95 holds back the functions it could inline and writes those still needed at the end of the file, in
order of first declaration (the decl node a redeclaration merges into keeps its place). So a function out of
place among the deferred ones was first declared elsewhere in retail's source; one out of place among those
written at definition was defined elsewhere. A marker function appended to the file separates the two groups.
Retail addresses come from match_lnxded.py's pairing, so only paired functions are placed.

With -d, each deferred function out of order is shown with where it is first declared (file:line, from
the preprocessed source), and the deferred ones in retail's order: the prototypes to reorder.

usage:
    python tools/gcc295/layout_lnxded.py [files] [-v] [-d]
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML
import match as M
import order as O

MARK = "\nextern void decl_order_call_(void);\nvoid decl_order_end_(void) {\n" + "decl_order_call_();\n" * 200 + "}\n"



def code_only(line):
    """LINE with string and character literals blanked, so their braces don't count."""
    return re.sub(r'"(?:[^"\\]|\\.)*"' + r"|'(?:[^'\\]|\\.)*'", '""', line)

def split_written(src):
    """(names written at definition, names deferred), in the order written, or None."""
    rel = os.path.relpath(src, ML.SRC).replace("\\", "/")
    tmp = os.path.join(os.path.dirname(src), "_mark_" + os.path.basename(src))
    with open(tmp, "w", encoding="latin1") as f:
        f.write('#include "%s"\n' % os.path.basename(src))
        f.write(MARK.replace("extern void", 'extern "C" void') if rel in ML.REAL_CXX else MARK)
    try:
        obj, errs = compile_as(tmp, rel)
    finally:
        os.remove(tmp)
    if not obj:
        return None
    rows = O.object_layout(obj)
    names = [r[1] for r in rows]
    i = next(k for k, n in enumerate(names) if n.startswith("decl_order_end_"))
    return names[:i], names[i + 1:]


def compile_as(tmp, rel):
    """compile TMP with the flags match_lnxded.py gives REL."""
    real_cxx = ML.REAL_CXX
    try:
        ML.REAL_CXX = real_cxx + (os.path.relpath(tmp, ML.SRC).replace("\\", "/"),) if rel in real_cxx else real_cxx
        # TMP sits beside REL under another name, so REL's per-file flags are passed (a repeated -g is harmless)
        return ML.compile_one(tmp, " ".join([ML.FLAGS] + ML.file_flags(rel)))
    finally:
        ML.REAL_CXX = real_cxx


def first_declarations(src):
    """{name: (file, line)} for the first file-scope mention of each NAME( in SRC's preprocessed text."""
    rel = os.path.relpath(src, ML.SRC).replace("\\", "/")
    out = os.path.join(ML.OUT, "layout_decl.i")
    lang = (["-xc"] if rel not in ML.REAL_CXX else ["-xc++", "-fpermissive"]) if src.endswith(".cpp") else []
    subprocess.run([M.GCC] + ML.FLAGS.split() + ML.file_flags(rel) + ["-I" + os.path.join(ML.SRC, "qcommon")] + lang + ["-E", src, "-o", out],
                   stderr=subprocess.PIPE)
    sites = {}
    depth = 0
    cur, line = src, 1
    for raw in open(out, encoding="latin1"):
        m = re.match(r'^# (\d+) "([^"]*)"', raw)
        if m:
            line, cur = int(m.group(1)), m.group(2)
            continue
        if depth == 0:
            for name in re.findall(r"\b([A-Za-z_]\w*)\s*\(", raw):
                sites.setdefault(name, (os.path.relpath(cur, ML.SRC).replace("\\", "/") if os.path.isabs(cur) else cur, line))
        code = code_only(raw)
        depth += code.count("{") - code.count("}")
        line += 1
    return sites


def main():
    verbose = "-v" in sys.argv
    decls = "-d" in sys.argv
    files = [os.path.abspath(f) for f in sys.argv[1:] if not f.startswith("-")] or ML.sources()
    retail = ML.Retail()
    units = ML.analyse(files, ML.FLAGS, retail, None)
    total = 0
    for u in units:
        pcs = {n: pc for n, b, m, pc, st in u.rows if pc is not None}
        src = os.path.join(ML.SRC, u.rel)
        s = split_written(src)
        if not s:
            print("%-30s failed to compile with the marker" % u.rel)
            continue
        written, deferred = s
        bad = []
        for group, names in (("written", written), ("deferred", deferred)):
            placed = [n for n in names if n in pcs]
            for i in O.moved_functions([pcs[n] for n in placed]) if placed else []:
                bad.append((group, placed[i]))
        # a deferred function retail has among the written ones (or the reverse) can't be fixed by either order
        last_written = max([pcs[n] for n in written if n in pcs] or [0])
        first_deferred = min([pcs[n] for n in deferred if n in pcs] or [1 << 32])
        cross = [n for n in deferred if n in pcs and pcs[n] < last_written] + \
                [n for n in written if n in pcs and pcs[n] > first_deferred]
        total += len(bad)
        if bad or cross or verbose:
            print("%-30s %3d written, %3d deferred; out of order: %d written, %d deferred; across the groups: %d" % (
                u.rel, len(written), len(deferred), sum(1 for g, n in bad if g == "written"),
                sum(1 for g, n in bad if g == "deferred"), len(cross)))
            if decls and any(g == "deferred" for g, n in bad):
                sites = first_declarations(src)
                for n in sorted((n for n in deferred if n in pcs), key=lambda n: pcs[n]):
                    print("     %s %-40s %#x  %s:%d" % ("*" if ("deferred", n) in bad else " ", n, pcs[n],
                                                      *sites.get(n, ("?", 0))))
            if verbose:
                for group, names in (("written", written), ("deferred", deferred)):
                    for n in names:
                        mark = "*" if (group, n) in bad else ("x" if n in cross else " ")
                        print("     %s %-8s %-40s %s" % (mark, group, n, hex(pcs[n]) if n in pcs else "-"))
    print("%d functions out of order within their group" % total)


if __name__ == "__main__":
    main()
