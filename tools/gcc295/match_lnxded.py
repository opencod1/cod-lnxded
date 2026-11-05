"""Compile the engine with GCC 2.95.2 and compare its functions with retail cod_lnxded.

Retail has no symbols, so functions pair up by object: lnxded_map.py's .eh_frame groups are objects,
and the group most of a file's functions match is its object. Within a group a function pairs with the
same-sized function whose bytes match (our relocated fields masked), then with the same-sized one
that is closest, then with the nearest in size. Those last pairings are guesses: --list shows them.

Padding inside a function depends on its address, so each function is then compiled at its pair's
address mod 16, as match.py does, and compared again. That pairs functions whose only difference
was their place, which also corrects the guesses.

usage:
    python tools/gcc295/match_lnxded.py [files] [-v] [--list] [--diff NAME] [--flags ...] [--save]

matching_lnxded.txt lists what matched at the last --save; losing one is reported as REGRESSED.
"""
import argparse
import difflib
import glob
import os
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match as M
import lnxded_map as L

OUT = os.path.join(M.OUT, "lnxded")
FLAGS = "-O3 -DNDEBUG -DDEDICATED -fexceptions"
SRC = os.path.join(M.REPO, "src")
REAL_CXX = ("universal/stl_comdats.cpp", "script/scr_vm.cpp")
BASELINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "matching_lnxded.txt")
# id's assembly: where retail has each one's .text. No .eh_frame, so it's compared as a whole.
ASSEMBLY = {"unix/matha.s": 0x80c861c, "unix/snapvector.nasm": 0x80c8810}
NASM = os.path.join(M.REPO, "toolchain", "gcc295", "bin", "nasm.exe")
# retail built these the same for both binaries, so they get the game's define here too
AS_IN_GAME = ("universal/com_math.c", "universal/q_shared.c", "universal/q_parse.c")
# not part of retail, or included by another file
EXCLUDE = ("qcommon/statmonitor.c", "universal/com_math_lnxded.c", "universal/memorytree.cpp")


def sources():
    out = []
    for pat in ("qcommon/*.c", "server_mp/*.c", "universal/*.c", "universal/*.cpp", "script/*.c", "script/*.cpp",
                "xanim/*.cpp", "zlib/zlib-1.1.4/*.c", "null/*.c", "unix/*.c", "botlib/*.c"):
        out += sorted(glob.glob(os.path.join(SRC, pat)))
    return [s for s in out if os.path.relpath(s, SRC).replace("\\", "/") not in EXCLUDE]


def compile_one(src, flags):
    rel = os.path.relpath(src, SRC).replace("\\", "/")
    base = os.path.splitext(rel)[0].replace("/", "_")
    asm = os.path.join(OUT, base + ".s")
    obj = os.path.join(OUT, base + ".o")
    lang = ["-xc"] if src.endswith(".cpp") and rel not in REAL_CXX else []
    inc = ["-I" + os.path.join(SRC, "qcommon")]
    extra = ["-DGAMEDLL"] if rel in AS_IN_GAME else []
    r = subprocess.run([M.GCC] + flags.split() + extra + inc + lang + ["-S", src, "-o", asm], stderr=subprocess.PIPE, text=True)
    if r.returncode:
        errs = [l for l in r.stderr.splitlines() if "warning:" not in l and "In file included" not in l
                and not l.strip().startswith("from ")]
        return None, errs
    if M.gas.assemble(asm, obj):
        return None, ["assembler failed: " + asm]
    return obj, []


def compile_assembly(rel):
    """As Q3's Makefile does: through cpp, with -DELF."""
    src = os.path.join(SRC, rel)
    obj = os.path.join(OUT, os.path.splitext(rel)[0].replace("/", "_") + ".o")
    if rel.endswith(".nasm"):
        cmd = [NASM, "-f", "elf", "-o", obj, src]
    else:
        cmd = [M.GCC, "-DELF", "-xassembler-with-cpp", "-I" + os.path.dirname(src), "-c", src, "-o", obj]
    r = subprocess.run(cmd, stderr=subprocess.PIPE, text=True)
    if r.returncode:
        raise SystemExit("%s failed:\n%s" % (rel, r.stderr[-1500:]))
    return obj


def compare_assembly(retail):
    """[(file, bytes the same, size)] for ASSEMBLY, our relocated fields masked."""
    out = []
    for rel, at in ASSEMBLY.items():
        e = M.Elf(compile_assembly(rel))
        s = e.sec(".text")
        code = e.d[s[4]:s[4] + s[5]]
        mask = set()
        if ".rel.text" in e.names:
            r = e.sec(".rel.text")
            for i in range(0, r[5], 8):
                off = struct.unpack_from("<I", e.d, r[4] + i)[0]
                mask.update(range(off, off + 4))
        theirs = retail.code(at, len(code))
        out.append((rel, sum(1 for i in range(len(code)) if code[i] == theirs[i] or i in mask), len(code)))
    return out


def function_strings(path):
    """{name: [(offset in the function, text)]}: the strings each function loads from .rodata."""
    e = M.Elf(path)
    out = {}
    if ".rel.text" not in e.names or ".rodata" not in e.names:
        return out
    text, rodata = e.names.index(".text"), e.names.index(".rodata")
    rd, sec, rel = e.sec(".rodata"), e.secs[text], e.sec(".rel.text")
    syms = e.symbols(".symtab")
    ranges = sorted((val, size, name) for name, val, size, info, shndx in syms if (info & 15) == 2 and shndx == text and size)
    for i in range(0, rel[5], 8):
        off, info = struct.unpack_from("<II", e.d, rel[4] + i)
        name, val, size, sinfo, shndx = syms[info >> 8]
        if name or shndx != rodata or info & 255 != 1:
            continue
        at = rd[4] + val + struct.unpack_from("<i", e.d, sec[4] + off)[0]
        end = e.d.find(b"\0", at, at + 400)
        if end <= at or not all(32 <= c < 127 or c in (9, 10) for c in e.d[at:end]):
            continue
        for v, sz, fn in ranges:
            if v <= off < v + sz:
                out.setdefault(fn, []).append((off - v, e.d[at:end]))
                break
    return out


def strings_agree(retail, pc, strs):
    ro = retail.e.sec(".rodata")
    t = retail.t
    for off, text in strs:
        v = struct.unpack_from("<I", retail.e.d, t[4] + pc + off - t[3])[0]
        if not ro[3] <= v < ro[3] + ro[5]:
            return False
        o = ro[4] + v - ro[3]
        if retail.e.d[o:o + len(text) + 1] != text + b"\0":
            return False
    return True


def object_functions(path):
    """[(name, bytes, masked offsets)] for every function in the object's .text, in order."""
    e = M.Elf(path)
    if ".text" not in e.names:
        return []
    text = e.names.index(".text")
    sec = e.secs[text]
    code = e.d[sec[4]:sec[4] + sec[5]]
    relocs = set()
    if ".rel.text" in e.names:
        s = e.sec(".rel.text")
        for i in range(0, s[5], 8):
            off = struct.unpack_from("<I", e.d, s[4] + i)[0]
            relocs.update(range(off, off + 4))
    out = []
    for name, val, size, info, shndx in sorted(e.symbols(".symtab"), key=lambda s: s[1]):
        if (info & 15) == 2 and shndx == text and size:
            body = code[val:val + size]
            mask = {i - val for i in relocs if val <= i < val + size} | M.local_call_fields(body)
            out.append((name, body, mask))
    return out


class Retail:
    def __init__(self):
        self.e = M.Elf(L.RETAIL)
        self.t = self.e.sec(".text")
        self.groups = [fs for c, fs in L.frames(self.e)]

    def code(self, pc, size):
        o = self.t[4] + pc - self.t[3]
        return self.e.d[o:o + size]


def same(body, mask, r):
    return len(body) == len(r) and all(body[i] == r[i] or i in mask for i in range(len(body)))


def closeness(body, r):
    n = min(len(body), len(r))
    return sum(1 for i in range(n) if body[i] == r[i]) / max(len(body), len(r), 1)


def pair(funcs, retail, g, strs={}):
    """[(name, body, mask, pc or None, state)], pairing FUNCS with group G's functions. Functions can be
    identical with relocations masked, so ones whose strings agree go first."""
    left = list(retail.groups[g]) if g is not None and g < len(retail.groups) else []
    out = {}
    for name, body, mask in funcs:
        if strs.get(name):
            for k, (pc, size) in enumerate(left):
                if size == len(body) and same(body, mask, retail.code(pc, size)) and strings_agree(retail, pc, strs[name]):
                    out[name] = (pc, "match")
                    del left[k]
                    break
    for name, body, mask in funcs:
        if name in out:
            continue
        for k, (pc, size) in enumerate(left):
            if size == len(body) and same(body, mask, retail.code(pc, size)):
                out[name] = (pc, "match")
                del left[k]
                break
    for name, body, mask in funcs:
        if name in out:
            continue
        best = None
        for k, (pc, size) in enumerate(left):
            if size == len(body):
                c = closeness(body, retail.code(pc, size))
                if best is None or c > best[0]:
                    best = (c, k, pc)
        if best:
            out[name] = (best[2], "differs")
            del left[best[1]]
    # nearest in size for the rest, closest pairs first
    rest = [f for f in funcs if f[0] not in out]
    pairs = sorted((abs(len(f[1]) - size), i, k) for i, f in enumerate(rest) for k, (pc, size) in enumerate(left))
    took_f, took_r = set(), set()
    for d, i, k in pairs:
        if i not in took_f and k not in took_r:
            took_f.add(i)
            took_r.add(k)
            out[rest[i][0]] = (left[k][0], "size")
    return [(n, b, m) + out.get(n, (None, "extra")) for n, b, m in funcs], [x for k, x in enumerate(left) if k not in took_r]


def show_diff(name, body, retail, pc, size):
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.syntax = capstone.CS_OPT_SYNTAX_ATT
    a = ["%s %s" % (i.mnemonic, i.op_str) for i in md.disasm(body, 0)]
    b = ["%s %s" % (i.mnemonic, i.op_str) for i in md.disasm(retail.code(pc, size), 0)]
    print("== %s: ours %d bytes, retail %#x %d bytes" % (name, len(body), pc, size))
    for l in difflib.unified_diff(a, b, "ours", "retail", lineterm="", n=2):
        print("   " + l[:90])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--list", action="store_true", help="list each file's functions that don't match")
    ap.add_argument("--diff", action="append", default=[])
    ap.add_argument("--flags", default=FLAGS)
    ap.add_argument("--save", action="store_true", help="record what matches (needs a full run)")
    a = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    retail = Retail()
    # which group: the one whose functions most of the file's match, by bytes
    index = {}
    for g, fs in enumerate(retail.groups):
        for pc, size in fs:
            index.setdefault(size, []).append((pc, g))
    tot = hit = nbytes = rbytes = 0
    failed = []
    matched, compared = set(), set()
    for src in [os.path.abspath(f) for f in a.files] or sources():
        rel = os.path.relpath(src, SRC).replace("\\", "/")
        obj, errs = compile_one(src, a.flags)
        if not obj:
            failed.append(rel)
            print("%-30s FAILED: %s" % (rel, errs[0][-90:] if errs else "?"))
            if a.v:
                print("\n".join("    " + x[-130:] for x in errs[:12]))
            continue
        funcs = object_functions(obj)
        votes = {}
        for name, body, mask in funcs:
            for pc, g in index.get(len(body), []):
                if same(body, mask, retail.code(pc, len(body))):
                    votes[g] = votes.get(g, 0) + len(body)
        g = max(votes, key=votes.get) if votes else None
        rows, left = pair(funcs, retail, g, function_strings(obj))
        # again with each function at its pair's address
        base = os.path.splitext(rel)[0].replace("/", "_")
        placed = {r[0]: (r[3],) for r in rows if r[3]}
        asm, obj2 = os.path.join(OUT, base + ".s"), os.path.join(OUT, base + ".placed.o")
        M.place_like_retail(asm, placed)
        if placed and not M.gas.assemble(asm, obj2):
            funcs = object_functions(obj2)
            rows, left = pair(funcs, retail, g, function_strings(obj2))
        hits = sum(1 for r in rows if r[4] == "match")
        compared.update(rel + ":" + r[0] for r in rows)
        matched.update(rel + ":" + r[0] for r in rows if r[4] == "match")
        tot += len(funcs)
        hit += hits
        nbytes += sum(len(r[1]) for r in rows if r[4] == "match")
        print("%-30s %4d/%-4d match, object %-3s (%d retail functions)" % (rel, hits, len(funcs), g, len(retail.groups[g]) if g is not None else 0))
        if a.list:
            for n, b, m, pc, st in rows:
                if st != "match":
                    size = dict(retail.groups[g]).get(pc) if pc else None
                    print("     %-8s %-42s %6d %s" % (st, n, len(b), "retail %#x %d" % (pc, size) if pc else ""))
            for pc, size in left:
                print("     unpaired retail %#x %d" % (pc, size))
        for n, b, m, pc, st in rows:
            if n in a.diff and pc:
                show_diff(n, b, retail, pc, dict(retail.groups[g])[pc])
    if not a.files:
        for rel, n, size in compare_assembly(retail):
            print("%-30s %d of %d bytes the same" % (rel, n, size))
    print("\n%d functions compiled, %d match (%d bytes); retail has %d functions, %d files failed"
          % (tot, hit, nbytes, sum(len(f) for f in retail.groups), len(failed)))
    if failed:
        print("failed:", " ".join(failed))
    base = set(open(BASELINE).read().split()) if os.path.isfile(BASELINE) else set()
    lost = sorted((base & compared) - matched)
    if lost:
        print("\nREGRESSED (matched before): " + " ".join(lost))
    if a.save:
        if a.files:
            raise SystemExit("--save needs a full run (no file arguments)")
        open(BASELINE, "w", newline="\n").write("\n".join(sorted(matched)) + "\n")
        print("saved %d matching functions" % len(matched))


if __name__ == "__main__":
    main()
