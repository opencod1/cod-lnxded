"""Rank cod_lnxded's unmatched functions by how many instructions differ from their retail pair, smallest first.

Instructions are aligned by mnemonic and compared with our relocated fields masked, so the count is roughly the
number of lines to explain. Pairs from match_lnxded.py's analysis (a size mismatch can be a wrong pair).

usage:
    python tools/gcc295/triage.py [files] [--top N]
"""
import difflib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML
import capstone


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    top = int(sys.argv[sys.argv.index("--top") + 1]) if "--top" in sys.argv else 1000
    if "--top" in sys.argv:
        args.remove(str(top))
    r = ML.Retail()
    sizes = {pc: size for fs in r.groups for pc, size in fs}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    rows = []
    for u in ML.analyse([os.path.abspath(f) for f in args] or ML.sources(), ML.FLAGS, r, None):
        for n, b, m, pc, st in u.rows:
            if st == "match" or pc is None:
                continue
            A = list(md.disasm(b, 0))
            B = list(md.disasm(r.code(pc, sizes[pc]), 0))
            sm = difflib.SequenceMatcher(None, [i.mnemonic for i in A], [i.mnemonic for i in B], autojunk=False)
            nd = 0
            for op, i0, i1, j0, j1 in sm.get_opcodes():
                if op != "equal":
                    nd += max(i1 - i0, j1 - j0)
                    continue
                for k in range(i1 - i0):
                    x, y = A[i0 + k], B[j0 + k]
                    if x.size != y.size or any(x.bytes[q] != y.bytes[q] and x.address + q not in m for q in range(x.size)):
                        nd += 1
            rows.append((nd, u.rel, n, st, len(b), sizes[pc], pc))
    rows.sort()
    for nd, rel, n, st, a, b, pc in rows[:top]:
        print("%5d  %-28s %-40s %-7s %5d %5d %#x" % (nd, rel, n, st, a, b, pc))


if __name__ == "__main__":
    main()
