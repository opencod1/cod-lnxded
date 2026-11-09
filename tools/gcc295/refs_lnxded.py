"""Check what matched engine functions refer to, which match_lnxded.py masks.

A function can match retail byte for byte, relocated fields aside, while calling something else or
loading another string. This goes through each matched function's relocations:
- a call or reference to a named function: retail's target must be the function that name is paired
  with, when it's paired;
- a string in .rodata: retail's operand must point at the same text;
- any other symbol: every reference has to agree on one retail address, and different symbols on
  different addresses.

usage:
    python tools/gcc295/refs_lnxded.py [files] [-v]
"""
import argparse
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import match_lnxded as X


def cstring(d, at):
    e = d.find(b"\0", at, at + 400)
    return d[at:e] if e >= 0 else None


def references(u, n, pc, k, re_, t, ro):
    """(kind, name, addend, retail target, ours string) for each relocation in matched function N."""
    e = M.Elf(u.objs[k])
    syms = e.symbols(".symtab")
    # the function's own section: .text, or a .gnu.linkonce.t one
    start, text = next((val, shndx) for name, val, size, info, shndx in syms
                       if name == n and (info & 15) == 2 and size
                       and (e.names[shndx] == ".text" or e.names[shndx].startswith(".gnu.linkonce.t.")))
    if ".rel" + e.names[text] not in e.names:
        return []
    sec = e.secs[text]
    size = len(u.funcs[k][n][0])
    rel = e.sec(".rel" + e.names[text])
    rd = e.sec(".rodata") if ".rodata" in e.names else None
    rodata = e.names.index(".rodata") if rd else -1
    out = []
    for i in range(0, rel[5], 8):
        off, info = struct.unpack_from("<II", e.d, rel[4] + i)
        if not start <= off < start + size:
            continue
        kind = info & 255
        name, val, sz, sinfo, shndx = syms[info >> 8]
        add = struct.unpack_from("<i", e.d, sec[4] + off)[0]
        field = pc + off - start
        word = struct.unpack_from("<I", re_.d, t[4] + field - t[3])[0]
        target = (field + 4 + word) & 0xffffffff if kind == 2 else word
        text_ = None
        if not name and shndx == rodata and rd:
            text_ = cstring(e.d, rd[4] + add + val)
        out.append((kind, name, add, target, text_, (sinfo & 15) == 2 or shndx == 0))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    os.makedirs(X.OUT, exist_ok=True)
    retail = X.Retail()
    re_ = retail.e
    t = re_.sec(".text")
    ro = re_.sec(".rodata")
    units = X.analyse(X.sources(), X.FLAGS, retail)
    where = {}
    body = {}
    for u in units:
        for r in u.rows:
            if r[4] == "match":
                where[r[0]] = r[3]
                body[r[0]] = r
    refs = {}
    for u in units:
        for n, b, m, pc, st in u.rows:
            if st == "match":
                # the variant that was paired: the one at retail's offset, or the plain object (match_lnxded)
                k = pc % 16 if u.funcs[pc % 16][n][0] == b else "nat"
                refs[(u.rel, n)] = references(u, n, pc, k, re_, t, ro)
    at = {v: k for k, v in where.items()}
    # callees' bytes can be identical to another function's, in which case the call doesn't say the
    # pairing is wrong, only which of the two this name is. Masked bytes alone aren't enough: wrappers
    # that differ only in what they call (Hunk_AllocInternal, Hunk_AllocLowInternal) mask to the same
    # bytes, so twins must also refer to the same things.
    sig = {}
    for (rel_, n_), rows_ in refs.items():
        sig[n_] = tuple((k_, nm_, ad_, tx_) for k_, nm_, ad_, tg_, tx_, f_ in rows_)
    def same_bytes(x, y):
        return (x in body and y in body and len(body[x][1]) == len(body[y][1])
                and X.same(body[x][1], body[x][2] | body[y][2], body[y][1]) and sig.get(x) == sig.get(y))
    def identical_to(name):
        return {y for y in body if y != name and same_bytes(name, y)}
    bad = {}
    sym_addr = {}
    addr_sym = {}
    checked = 0
    for (rel, n), rows in refs.items():
        ambiguous_owner = bool(identical_to(n))
        for kind, name, add, target, text_, is_func in rows:
            checked += 1
            if text_ is not None:
                ours = text_
                theirs = cstring(re_.d, ro[4] + target - ro[3]) if ro[3] <= target < ro[3] + ro[5] else None
                # a short one is more likely a switch's jump table
                if ours and len(ours) >= 4 and all(32 <= c < 127 or c in (9, 10) for c in ours) and ours != theirs and not ambiguous_owner:
                    bad.setdefault(rel + ":" + n, []).append("string %r, retail %r" % (ours[:40], (theirs or b"")[:40]))
                continue
            if not name:
                continue
            if kind == 2:
                if ambiguous_owner:
                    continue
                if name not in where:
                    # an unmatched callee can't be checked against its own address, but retail's call
                    # mustn't land on a function that is paired with something else
                    other = at.get(target)
                    if (other is not None and re.sub(r"__F\w*$", "", other) != re.sub(r"__F\w*$", "", name)
                            and not same_bytes(name, other)):
                        bad.setdefault(rel + ":" + n, []).append("calls %s (unpaired), retail's goes to %#x %s" % (name, target, other))
                    continue
                if where[name] == target:
                    continue
                if target in at and same_bytes(name, at[target]):
                    continue
                # or retail itself has two functions with these bytes (empty stubs), which we may pair either way
                if name in body:
                    size = len(body[name][1])
                    if re_.d[t[4] + where[name] - t[3]:][:size] == re_.d[t[4] + target - t[3]:][:size]:
                        continue
                bad.setdefault(rel + ":" + n, []).append("calls %s (retail %#x), retail's goes to %#x%s" % (name, where[name], target, " " + at[target] if target in at else ""))
                continue
            if ambiguous_owner:
                continue
            base = target - add
            old = sym_addr.get(name)
            if old is not None and old != base:
                bad.setdefault(rel + ":" + n, []).append("%s%+d is %#x here, so %#x, and %#x elsewhere" % (name, add, target, base, old))
            sym_addr.setdefault(name, base)
            other = addr_sym.setdefault(base, name)
            if other != name:
                bad.setdefault(rel + ":" + n, []).append("%s and %s are both %#x" % (name, other, base))
    print("%d references checked in %d matched functions" % (checked, len(where)))
    want = {os.path.relpath(os.path.abspath(f), X.SRC).replace("\\", "/") for f in a.files}
    shown = {k: v for k, v in bad.items() if not want or k.split(":")[0] in want}
    print("%d functions refer to something else" % len(shown))
    for k in sorted(shown):
        print("  " + k)
        for x in shown[k][:(99 if a.v else 3)]:
            print("      " + x)


if __name__ == "__main__":
    main()
