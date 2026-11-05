"""Check what each instruction's data operand points at, on both sides.

match.py masks relocated fields and relocs.py compares exported symbols, but neither sees which
constant or string an instruction loads: both sides just say "somewhere in .rodata". This follows
every operand that points into .rodata or .data, in our object and in retail, and compares the
bytes there: the whole string for text, otherwise 4 bytes (8 for a double load).

usage:
    python tools/gcc295/refs.py [-v] [files...]
"""
import argparse
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import order as O
import sections as X


def relocations(e):
    """{offset in .text: (symbol's section name, symbol name, type)}."""
    out = {}
    if ".rel.text" not in e.names:
        return out
    r = e.sec(".rel.text")
    syms = e.symbols(".symtab")
    for k in range(0, r[5], 8):
        off, info = struct.unpack_from("<II", e.d, r[4] + k)
        name, val, size, sinfo, shndx = syms[info >> 8]
        sec = e.names[shndx] if 0 < shndx < len(e.names) else None
        out[off] = (sec, name, val, info & 255)
    return out


def is_text(b):
    n = 0
    while n < len(b) and b[n] and (32 <= b[n] < 127 or b[n] in (9, 10, 13, 21) or b[n] >= 128):
        n += 1
    return n >= 2 and n < len(b) and b[n] == 0, n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args()
    R = M.retail_funcs()
    retail = M.Elf(M.RETAIL)
    rtext = retail.sec(".text")
    sections = {}
    for name in (".rodata", ".data"):
        s = retail.sec(name)
        sections[name] = (s[3], s[5], retail.d[s[4]:s[4] + s[5]])
    total = same = skipped = tables = 0
    bad = []
    for src in a.files or M.game_sources():
        obj = O.laid_out(src, R)
        if not obj:
            continue
        e = M.Elf(obj)
        rel = relocations(e)
        text = e.sec(".text")
        code = e.d[text[4]:text[4] + text[5]]
        data = {}
        masks = {}
        for name in sections:
            if name in e.names:
                s = e.sec(name)
                data[name] = e.d[s[4]:s[4] + s[5]]
                masks[name] = X.relocated(e, name)
        for off, name, size, glob in O.object_layout(obj):
            if name not in R or len(R[name][1]) < size:
                continue
            rcode = bytes(R[name][1])
            for at in range(off, off + size):
                if at not in rel:
                    continue
                sec, sym, val, typ = rel[at]
                if sec not in data or typ != 1:
                    continue
                where = struct.unpack_from("<I", code, at)[0] + val
                rva = struct.unpack_from("<I", rcode, at - off)[0]
                base, length, rdata = sections[sec]
                if not base <= rva < base + length:
                    skipped += 1
                    if a.v:
                        print("  elsewhere: %-22s %-30s +%#x ours %s+%#x retail %#x" % (os.path.basename(src), name, at - off, sec, where, rva))
                    continue
                ours = data[sec][where:]
                theirs = rdata[rva - base:]
                text_, n = is_text(ours[:600])
                # a double load reads 8 bytes; a float's bytes can look like text, so either will do
                op = code[at - 2:at]
                words = 8 if op[0:1] in (b"\xdd", b"\xdc") else 4
                ok = ours[:words] == theirs[:words]
                if text_:
                    ok = ok or ours[:n + 1] == theirs[:n + 1]
                n = words
                if any(where + i in masks[sec] for i in range(n)):
                    tables += 1
                    continue
                total += 1
                same += ok
                if not ok:
                    bad.append((os.path.basename(src), name, at - off, bytes(ours[:min(n + 1, 40)]), bytes(theirs[:min(n + 1, 40)])))
    print("%d operands into .rodata and .data: %d point at the same bytes, %d differ; %d at pointer tables, %d elsewhere in retail" % (total, same, total - same, tables, skipped))
    for base, name, at, x, y in bad[:None if a.v else 60]:
        print("  %-22s %-30s +%#x\n      ours   %r\n      retail %r" % (base, name, at, x, y))


if __name__ == "__main__":
    main()
