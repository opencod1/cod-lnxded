"""Show the runs of instructions only one side has, for one engine function: missing or extra code.

Instructions are aligned by mnemonic (as triage.py does); a run of inserted or deleted instructions at least
MIN long is printed with the retail (or our) instructions in it, which is usually enough to tell whether it's
code we're missing, code we have that retail doesn't, or a block laid out elsewhere.

usage:
    python tools/gcc295/gaps_lnxded.py FILE NAME [--min N]
"""
import difflib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML
import capstone


def main():
    path, name = os.path.abspath(sys.argv[1]), sys.argv[2]
    least = int(sys.argv[sys.argv.index("--min") + 1]) if "--min" in sys.argv else 6
    r = ML.Retail()
    sizes = {pc: size for fs in r.groups for pc, size in fs}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.syntax = capstone.CS_OPT_SYNTAX_ATT
    for u in ML.analyse([path], ML.FLAGS, r, None):
        for n, b, m, pc, st in u.rows:
            if n != name and not n.startswith(name + "__"):
                continue
            A = list(md.disasm(b, 0))
            B = list(md.disasm(r.code(pc, sizes[pc]), 0))
            print("== %s: ours %d bytes, retail %#x %d bytes" % (n, len(b), pc, sizes[pc]))
            sm = difflib.SequenceMatcher(None, [i.mnemonic for i in A], [i.mnemonic for i in B], autojunk=False)
            for op, i0, i1, j0, j1 in sm.get_opcodes():
                extra = (j1 - j0) - (i1 - i0)
                if op == "equal" or abs(extra) < least:
                    continue
                side, ins = ("retail", B[j0:j1]) if extra > 0 else ("ours", A[i0:i1])
                print("-- %s only, %d instructions (ours %#x, retail %#x):" % (side, abs(extra),
                      A[min(i0, len(A) - 1)].address, B[min(j0, len(B) - 1)].address))
                for i in ins[:40]:
                    print("     %5x %s %s" % (i.address, i.mnemonic, i.op_str))
            return
    print("not found: " + name)


if __name__ == "__main__":
    main()
