"""Pair our stack slots with retail's for one function, which gives retail's declaration order.

Takes the instructions that align once constants are masked and prints each ebp offset of ours
with the retail offset it lines up with. Arrays are laid out in declaration order from the top
of the frame, and pseudos that get no register follow in pseudo order, so the retail column reads
as the order the locals were declared in. See docs/porting-notes.md.

usage:
    python tools/gcc295/slots.py FILE NAME
"""
import collections
import difflib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import capstone


def main():
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.syntax = capstone.CS_OPT_SYNTAX_ATT
    R = M.retail_funcs()
    src, name = sys.argv[1], sys.argv[2]
    ours = bytes(M.object_funcs(M.compile_one(src, M.DEFAULT_FLAGS, False, R))[name][0])
    retail = bytes(R[name][1])

    def listing(code):
        return [i.mnemonic + " " + i.op_str for i in md.disasm(code, 0)]

    def key(ins):
        ins = re.sub(r"\bcall[l]? .*", "call", ins)
        ins = re.sub(r"^(j[a-z]+) .*", r"\1", ins)
        return re.sub(r"-?0x[0-9a-f]+|\b\d+\b", "N", ins)

    a, b = listing(ours), listing(retail)
    sm = difflib.SequenceMatcher(None, [key(x) for x in a], [key(x) for x in b], autojunk=False)
    pairs = collections.Counter()
    for op, i1, i2, j1, j2 in sm.get_opcodes():
        if op == "equal":
            for x, y in zip(a[i1:i2], b[j1:j2]):
                for p, q in zip(re.findall(r"(-0x[0-9a-f]+)\(%ebp", x), re.findall(r"(-0x[0-9a-f]+)\(%ebp", y)):
                    pairs[(p, q)] += 1
    print("ours -> retail (instructions aligned: %.4f)" % sm.ratio())
    for (p, q), n in sorted(pairs.items(), key=lambda kv: -int(kv[0][0], 16)):
        print("%8s -> %8s  x%d%s" % (p, q, n, "" if p == q else "  *"))


if __name__ == "__main__":
    main()
