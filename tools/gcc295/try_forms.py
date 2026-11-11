"""Try source variants of one function against retail cod_lnxded and put the file back.

Each variant is a list of (old, new) text replacements applied to FILE; every variant is compiled
with match_lnxded.py's analysis and NAME's status (match / differs / size, with our size) is printed.
Variants come from a Python file defining VARIANTS = {"label": [(old, new), ...], ...}.

usage:
    python tools/gcc295/try_forms.py FILE NAME VARIANTS.py [--keep LABEL] [--edit OTHER]
        --edit  apply the replacements to OTHER (a header or .inc that FILE includes) instead
"""
import os
import runpy
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML
import mutate as M


def status(path, name, retail):
    for u in ML.analyse([path], ML.FLAGS, retail, None):
        for n, b, m, pc, st in u.rows:
            if n == name or n.startswith(name + "__"):
                return "%-8s %5d  (%d in file match)" % (st, len(b), sum(1 for r in u.rows if r[4] == "match"))
    return "gone"


def main():
    path, name, vpath = os.path.abspath(sys.argv[1]), sys.argv[2], sys.argv[3]
    keep = sys.argv[sys.argv.index("--keep") + 1] if "--keep" in sys.argv else None
    target = os.path.abspath(sys.argv[sys.argv.index("--edit") + 1]) if "--edit" in sys.argv else path
    variants = runpy.run_path(vpath)["VARIANTS"]
    raw = open(target, "rb").read()
    text = raw.decode("latin1")
    nl = "\r\n" if "\r\n" in text else "\n"
    retail = ML.Retail()
    print("%-24s %s" % ("as is", status(path, name, retail)))
    try:
        for label, reps in variants.items():
            t = text
            ok = True
            for old, new in reps:
                old, new = old.replace("\n", nl), new.replace("\n", nl)
                if old not in t:
                    print("%-24s replacement not found: %r" % (label, old[:60]))
                    ok = False
                    break
                # within NAME's definition when the text is there (it can repeat in other functions)
                span = M.function_span(t, name.split("__")[0])
                if span and old in t[span[0]:span[1] + len(old)]:
                    k = t.index(old, span[0])
                    t = t[:k] + new + t[k + len(old):]
                else:
                    t = t.replace(old, new, 1)
            if not ok:
                continue
            open(target, "wb").write(t.encode("latin1"))
            print("%-24s %s" % (label, status(path, name, retail)))
            if label == keep:
                raw = t.encode("latin1")
    finally:
        open(target, "wb").write(raw)


if __name__ == "__main__":
    main()
