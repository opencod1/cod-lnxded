"""Find constants that differ between our unmatched engine functions and retail's: likely behaviour differences.

Instructions are aligned by mnemonic, as triage.py does; a pair with the same mnemonic whose immediates
($n) differ, both small enough not to be addresses, is printed. Register and slot differences are ignored,
so what's left is mostly a wrong constant, a different field offset in an immediate, or an equivalent
form GCC simplified differently (an and mask beside an or, say), which has to be read.

usage:
    python tools/gcc295/constants_lnxded.py [files]
"""
import difflib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML
import capstone


def imms(op_str):
    return [int(x, 16) if x.lower().startswith(("0x", "-0x")) else int(x)
            for x in re.findall(r"\$(-?(?:0x[0-9a-fA-F]+|\d+))", op_str)]


def main():
    files = [os.path.abspath(f) for f in sys.argv[1:]] or ML.sources()
    r = ML.Retail()
    sizes = {pc: size for fs in r.groups for pc, size in fs}
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.syntax = capstone.CS_OPT_SYNTAX_ATT
    for u in ML.analyse(files, ML.FLAGS, r, None):
        for n, b, m, pc, st in u.rows:
            if st == "match" or pc is None:
                continue
            A = list(md.disasm(b, 0))
            B = list(md.disasm(r.code(pc, sizes[pc]), 0))
            sm = difflib.SequenceMatcher(None, [i.mnemonic for i in A], [i.mnemonic for i in B], autojunk=False)
            hits = []
            for op, i0, i1, j0, j1 in sm.get_opcodes():
                if op != "equal":
                    continue
                for k in range(i1 - i0):
                    x, y = A[i0 + k], B[j0 + k]
                    ix, iy = imms(x.op_str), imms(y.op_str)
                    if ix and iy and len(ix) == len(iy) and ix != iy and all(abs(v) < 0x100000 for v in ix + iy):
                        # skip relocated fields (masked bytes in ours)
                        if any(x.address + q in m for q in range(x.size)):
                            continue
                        hits.append("%x: %s %s | %s %s" % (x.address, x.mnemonic, x.op_str, y.mnemonic, y.op_str))
            if hits:
                print("%s %s (%s)" % (u.rel, n, st))
                for h in hits[:12]:
                    print("    " + h)


if __name__ == "__main__":
    main()
