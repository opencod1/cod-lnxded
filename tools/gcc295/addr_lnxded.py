"""Which of our functions sits at a retail cod_lnxded address.

Pairs the engine with retail as match_lnxded.py does, then names the function that contains each address given
(matched, differing or size-mismatched pairs alike). Unpaired retail functions are shown by object and start.

usage:
    python tools/gcc295/addr_lnxded.py ADDR [ADDR ...] [--files FILE ...]   (addresses in hex)
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match_lnxded as ML


def main():
    args = sys.argv[1:]
    files = None
    if "--files" in args:
        i = args.index("--files")
        files = [os.path.abspath(f) for f in args[i + 1:]]
        args = args[:i]
    addrs = [int(a, 16) for a in args]
    retail = ML.Retail()
    units = ML.analyse(files or ML.sources(), ML.FLAGS, retail, None)
    spans = []
    for u in units:
        for name, body, mask, pc, state in u.rows:
            if pc is not None:
                spans.append((pc, pc + len(body), u.rel, name, state))
    starts = {}
    for g, fs in enumerate(retail.groups):
        for pc, size in fs:
            starts[pc] = (g, size)
    for a in addrs:
        hit = [s for s in spans if s[0] <= a < s[1]]
        if hit:
            pc, end, rel, name, state = hit[0]
            print("%#x  %s:%s +%#x  (%s)" % (a, rel, name, a - pc, state))
            continue
        own = [(pc, g, size) for pc, (g, size) in starts.items() if pc <= a < pc + size]
        if own:
            pc, g, size = own[0]
            print("%#x  unpaired retail function %#x (%d bytes) in object %d, +%#x" % (a, pc, size, g, a - pc))
        else:
            print("%#x  not in a retail function" % a)


if __name__ == "__main__":
    main()
