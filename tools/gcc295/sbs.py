"""Our function and retail cod_lnxded's side by side, instruction by instruction, after aligning them.

match_lnxded.py --diff shows a unified diff; this shows both columns in full with stars where they differ,
which reads better when registers or slots differ throughout.

usage:
    python tools/gcc295/sbs.py FILE NAME [--all]     (--all: also print the lines that are the same)
"""
import difflib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML
import capstone


def main():
    path, name = os.path.abspath(sys.argv[1]), sys.argv[2]
    show_all = "--all" in sys.argv
    r = ML.Retail()
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.syntax = capstone.CS_OPT_SYNTAX_ATT
    for u in ML.analyse([path], ML.FLAGS, r, None):
        for n, b, m, pc, st in u.rows:
            if n != name and not n.startswith(name + "__"):
                continue
            if pc is None:
                print("%s: no retail function paired" % n)
                return
            theirs = r.code(pc, ML_size(r, pc))
            A = list(md.disasm(b, 0))
            B = list(md.disasm(theirs, 0))
            ta = ["%s %s" % (i.mnemonic, i.op_str) for i in A]
            tb = ["%s %s" % (i.mnemonic, i.op_str) for i in B]
            print("== %s (%s): ours %d bytes, retail %#x %d bytes" % (n, st, len(b), pc, len(theirs)))
            sm = difflib.SequenceMatcher(None, [mnem(x) for x in ta], [mnem(x) for x in tb], autojunk=False)
            for op, i0, i1, j0, j1 in sm.get_opcodes():
                for k in range(max(i1 - i0, j1 - j0)):
                    x = A[i0 + k] if i0 + k < i1 else None
                    y = B[j0 + k] if j0 + k < j1 else None
                    sx = "%s %s" % (x.mnemonic, x.op_str) if x else ""
                    sy = "%s %s" % (y.mnemonic, y.op_str) if y else ""
                    diff = op != "equal" or not same(x, y, m)
                    if diff or show_all:
                        print("%s %4s %-44s %4s %s" % ("*" if diff else " ", "%x" % x.address if x else "",
                                                        sx[:44], "%x" % y.address if y else "", sy))
            return
    print("not found: " + name)


def mnem(t):
    return t.split(" ")[0]


def same(x, y, mask):
    if not x or not y or x.size != y.size:
        return False
    return all(x.bytes[k] == y.bytes[k] or x.address + k in mask for k in range(x.size))


def ML_size(r, pc):
    for fs in r.groups:
        for p, s in fs:
            if p == pc:
                return s
    return 0


if __name__ == "__main__":
    main()
