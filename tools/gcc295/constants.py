"""Compare the numeric constants each object loads with retail's, ignoring their order.

match.py masks relocated fields, so it can't see which constant an instruction loads: it passed
retail's random() dividing by -2^31 while ours divided by 32768. This takes each object's constant
pool from its assembly and counts each value against the 4-byte words of retail's .rodata for that
object, and reports values one side has more of.

usage:
    python tools/gcc295/constants.py [files...]
"""
import collections
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import order as O
import sections as X


def pool(src):
    """Counter of the constants GCC pooled for SRC, doubles as two words."""
    out = os.path.join(M.OUT, os.path.splitext(os.path.basename(src))[0] + ".constants.s")
    r = subprocess.run([M.GCC] + M.DEFAULT_FLAGS.split() + M.system_includes() + ["-S", src, "-o", out],
                       stderr=subprocess.PIPE)
    if r.returncode:
        return None
    lines = open(out, encoding="latin1").read().split("\n")
    words = collections.Counter()
    for i, l in enumerate(lines):
        if re.match(r"\.LC\d+:$", l):
            k = i + 1
            while k < len(lines) and re.match(r"\s*\.long\s+0x", lines[k]):
                for w in lines[k].split()[1].split(","):
                    words[int(w, 16)] += 1
                k += 1
    return words


def describe(w):
    return "%#010x (%g)" % (w, struct.unpack("<f", struct.pack("<I", w))[0])


def main():
    R = M.retail_funcs()
    objs = X.link_order(R, sys.argv[1:] or M.game_sources())
    retail = M.Elf(M.RETAIL)
    r = retail.sec(".rodata")
    data = retail.d[r[4]:r[4] + r[5]]
    all_ours = collections.Counter()
    cursor = 0
    extra = 0
    for src, obj in objs:
        ours = pool(src)
        if ours is None:
            continue
        all_ours += ours
    theirs = collections.Counter(struct.unpack_from("<I", data, i)[0] for i in range(0, len(data) - 3, 4))
    print("%d constants in our pools, %d distinct" % (sum(all_ours.values()), len(all_ours)))
    for w, n in sorted(all_ours.items()):
        if theirs[w] < n:
            print("  ours has %d, retail %d: %s" % (n, theirs[w], describe(w)))
            extra += n - theirs[w]
    print("%d constants more than retail has" % extra)


if __name__ == "__main__":
    main()
