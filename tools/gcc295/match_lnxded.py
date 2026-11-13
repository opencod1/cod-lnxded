"""Compile the engine with GCC 2.95.2 and compare its functions with retail cod_lnxded.

Retail has no symbols, so functions pair up by their bytes, our relocated fields masked, against the
functions lnxded_map.py reads from retail's .eh_frame. Padding inside a function depends on its address
mod 16, so each file is assembled four times, with its functions at 0, 4, 8 and 12, and each function
is compared with the retail functions at that offset.

Each retail function is claimed once. A file's home is the object most of its functions match. A
function goes to its home first, preferring one whose strings agree, then anywhere else, which --list
reports as "belongs in": the function is in the wrong file here. What doesn't match is shown beside
the nearest in size left in its home, which is a guess.

usage:
    python tools/gcc295/match_lnxded.py [files] [-v] [--list] [--diff NAME] [--flags ...] [--save]

matching_lnxded.txt lists what matched at the last --save; losing one is reported as REGRESSED.
"""
import argparse
import bisect
import itertools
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
# Retail's script and xanim files are C++ (bool returns, mangled names). The working build compiles most as C.
REAL_CXX = ("universal/stl_comdats.cpp",
            "script/scr_animtree.cpp", "script/scr_compiler.cpp", "script/scr_main.cpp", "script/scr_memorytree.cpp",
            "script/scr_parser.cpp", "script/scr_parsetree.cpp", "script/scr_stringlist.cpp",
            "script/scr_tempmemory.cpp", "script/scr_variable.cpp", "script/scr_vm.cpp",
            "xanim/dobj.cpp", "xanim/xanim.cpp", "xanim/xmodel.cpp")
BASELINE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "matching_lnxded.txt")
# id's assembly: where retail has each one's .text. No .eh_frame, so it's compared as a whole.
ASSEMBLY = {"unix/matha.s": 0x80c861c, "unix/snapvector.nasm": 0x80c8810}
NASM = os.path.join(M.REPO, "toolchain", "gcc295", "bin", "nasm.exe")
# retail built these the same for both binaries, so they get the game's define here too
AS_IN_GAME = ("universal/com_math.c", "universal/q_shared.c", "universal/q_parse.c")
# retail compiled zlib with debug information (-g), the rest without. -g leaves code alone except where line
# notes change the RTL the passes see: huft_build has one insn fewer before GCSE with it (335, so 167 buckets),
# which only gives retail's code; FS_AddPakFilesForGameDirectory keeps a copy with it that retail doesn't have.
DEBUG_DIRS = ("zlib/",)


def file_flags(rel):
    """The flags retail added for the file REL (relative to src/) to FLAGS."""
    return (["-DGAMEDLL"] if rel in AS_IN_GAME else []) + (["-g"] if rel.startswith(DEBUG_DIRS) else [])
# not part of retail, or included by another file
EXCLUDE = ("qcommon/statmonitor.c", "universal/com_math_lnxded.c", "universal/memorytree.cpp", "qcommon/crt_thunks.c",
           "universal/q_noise.c", "universal/surfaceflags.c")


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
    lang = (["-xc"] if rel not in REAL_CXX else ["-fpermissive"]) if src.endswith(".cpp") else []
    inc = ["-I" + os.path.join(SRC, "qcommon")]
    extra = file_flags(rel)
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


def text_same(obj, at, retail):
    """(bytes the same, size) of OBJ's .text against retail's at AT, our relocated fields masked."""
    e = M.Elf(obj)
    s = e.sec(".text")
    code = e.d[s[4]:s[4] + s[5]]
    mask = set()
    if ".rel.text" in e.names:
        r = e.sec(".rel.text")
        for i in range(0, r[5], 8):
            off = struct.unpack_from("<I", e.d, r[4] + i)[0]
            mask.update(range(off, off + 4))
    theirs = retail.code(at, len(code))
    return sum(1 for i in range(len(code)) if code[i] == theirs[i] or i in mask), len(code)


# gcc-2.95.2's libgcc members retail links after the unix layer, built as gcc's Makefile builds libgcc.a
# (LIBGCC2_CFLAGS, -fPIC; only the LIB2FUNCS_EH ones get -fexceptions), and where retail has their .text:
# _eh's starts with the PIC thunk ahead of object 80's first frame; frame.o has no frames (no -fexceptions).
RUNTIME = [("libgcc2.c", ["-DL_eh", "-fexceptions"], "_eh.o", 0x80c8890),
           ("frame.c", [], "frame.o", 0x80c9c10)]
# The C++ support members (cp/Make-lang.in's CXX_LIB2FUNCS) are retail's objects 81-84. g++ puts their
# inline members in .gnu.linkonce.t sections, which ld places at the end of .text, so they're compared
# function by function against the object's frames.
CXX_RUNTIME = [("cp/exception.cc", ["-fexceptions"], "exception.o", 81), ("cp/new2.cc", ["-DL_op_delete"], "opdel.o", 82),
               ("cp/tinfo.cc", [], "tinfo.o", 83), ("cp/tinfo2.cc", [], "tinfo2.o", 84)]


def compare_runtime(retail):
    """[(label, the same, size)]: bytes for the C members, functions for the C++ ones."""
    import link as K
    os.makedirs(K.OUT, exist_ok=True)
    flags = ["-O2", "-DIN_GCC", "-fPIC", "-DIN_LIBGCC2", "-D__GCC_FLOAT_NOT_NEEDED"] + K.GCCINC
    out = []
    for src, extra, obj, at in RUNTIME:
        o = K.gcc(os.path.join(K.GSRC, src), obj, flags + extra)
        out.append(("libgcc " + obj,) + text_same(o, at, retail))
    for src, extra, obj, g in CXX_RUNTIME:
        o = K.gcc(os.path.join(K.GSRC, src), obj, flags + ["-I" + os.path.join(K.GSRC, "cp", "inc")] + extra)
        left = list(retail.groups[g])
        hit = 0
        for n, b, m in object_functions(o):
            for k, (pc, size) in enumerate(left):
                if size == len(b) and same(b, m, retail.code(pc, size)):
                    hit += 1
                    del left[k]
                    break
        out.append(("libgcc %s (functions)" % obj, hit, len(retail.groups[g])))
    return out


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


def function_offsets(path):
    """{name: offset in its section} for the object's functions."""
    e = M.Elf(path)
    return {name: val for name, val, size, info, shndx in e.symbols(".symtab") if (info & 15) == 2 and size}


def object_functions(path):
    """[(name, bytes, masked offsets)] for every function in the object's .text, in order, then those g++ put in
    .gnu.linkonce.t sections (type info functions, inline members), which ld places at the end of retail's .text."""
    e = M.Elf(path)
    out = []
    for secname in [".text"] + [n for n in e.names if n.startswith(".gnu.linkonce.t.")]:
        if secname not in e.names:
            continue
        text = e.names.index(secname)
        sec = e.secs[text]
        code = e.d[sec[4]:sec[4] + sec[5]]
        relocs = set()
        if ".rel" + secname in e.names:
            s = e.sec(".rel" + secname)
            for i in range(0, s[5], 8):
                off = struct.unpack_from("<I", e.d, s[4] + i)[0]
                relocs.update(range(off, off + 4))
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


# functions this small are too alike to place outside their home
MIN_ELSEWHERE = 32
# files of stubs alike enough for the vote to go wrong
HOME = {"null/null_input.c": 30, "null/null_client.c": 29,
        # its two 22-byte Hunk wrappers also match sv_game_mp.c's getters, which outvote the misc_model strings
        "qcommon/cm_staticmodel.c": 5}


class Unit:
    """One compiled file: its variants' functions at each offset, and what they pair with."""
    def __init__(self, rel, objs):
        self.rel = rel
        self.objs = objs
        self.funcs = {k: {n: (b, m) for n, b, m in object_functions(o)} for k, o in objs.items()}
        self.order = [n for n, b, m in object_functions(objs[0])]
        self.strs = {k: function_strings(o) for k, o in objs.items()}
        self.natural = {name: val % 16 for name, val in function_offsets(objs["nat"]).items()}
        self.candidates = {}
        self.home = None
        self.rows = []


def assemble_variants(src, flags):
    """Compile SRC; {offset mod 16: object}, every function at that offset."""
    obj, errs = compile_one(src, flags)
    if not obj:
        return None, errs
    rel = os.path.relpath(src, SRC).replace("\\", "/")
    base = os.path.splitext(rel)[0].replace("/", "_")
    asm = os.path.join(OUT, base + ".s")
    text = open(asm, encoding="latin1").read()
    names = [n for n, b, m in object_functions(obj)]
    objs = {}
    for k in (0, 4, 8, 12):
        one = os.path.join(OUT, "%s.at%d.s" % (base, k))
        out = os.path.join(OUT, "%s.at%d.o" % (base, k))
        open(one, "w", encoding="latin1", newline="\n").write(text)
        M.place_like_retail(one, {n: (k,) for n in names})
        if M.gas.assemble(one, out):
            return None, ["assembler failed: " + one]
        objs[k] = out
    # the plain object too: gas relaxes a jump past an aligned label by where the label falls, so a function the
    # plain compile already puts at retail's offset mod 16 can come out as retail's only there
    objs["nat"] = obj
    return objs, []



def function_relocs(path, name):
    """[(offset in the function, symbol, kind, addend, symbol is a function)] for one function's relocations."""
    e = M.Elf(path)
    syms = e.symbols(".symtab")
    hit = [(val, shndx) for n, val, size, info, shndx in syms
           if n == name and (info & 15) == 2 and size and
           (e.names[shndx] == ".text" or e.names[shndx].startswith(".gnu.linkonce.t."))]
    if not hit:
        return []
    start, sh = hit[0]
    size = next(size for n, val, size, info, shndx in syms if n == name and shndx == sh and val == start)
    rn = ".rel" + e.names[sh]
    if rn not in e.names:
        return []
    sec = e.secs[sh]
    rel = e.sec(rn)
    out = []
    for i in range(0, rel[5], 8):
        off, info = struct.unpack_from("<II", e.d, rel[4] + i)
        if not start <= off < start + size:
            continue
        sn, sv, ssz, sinfo, sshndx = syms[info >> 8]
        add = struct.unpack_from("<i", e.d, sec[4] + off)[0]
        if not sn:
            continue
        # an extern's type is unknown here: a pc-relative field is a call, an absolute one data
        out.append((off - start, sn, info & 255, add, (info & 255) == 2))
    return out


def disambiguate(units, picked, retail):
    """Functions with identical masked bytes can take each other's retail address. Among each such group, choose
    the assignment whose relocations agree best with what the rest of the pairing says: a call goes to the
    function that name is paired with, and a global has one address."""
    T = retail.t
    def word(pc, off):
        return struct.unpack_from("<I", retail.e.d, T[4] + pc + off - T[3])[0]
    where = {n: pc for (rel, n), (pc, k) in picked.items()}
    relocs = {}
    unit_of = {u.rel: u for u in units}
    for (rel, n), (pc, k) in picked.items():
        relocs[(rel, n)] = function_relocs(unit_of[rel].objs[k], n)
    def target(pc, off, kind, add):
        w = word(pc, off)
        return ((pc + off + 4 + w) & 0xffffffff) if kind == 2 else (w - add) & 0xffffffff
    # groups: matched functions that could each take another's retail address (identical masked bytes, at
    # whichever of our offsets that address needs)
    owner = {pc: x for x, (pc, k) in picked.items()}
    cands = {}
    for x, (pc, k) in picked.items():
        u = unit_of[x[0]]
        cands[x] = {cp: ck for cp, ck in u.candidates.get(x[1], []) if cp in owner}
    parent = {x: x for x in picked}
    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x
    for x in picked:
        for cp in cands[x]:
            y = owner[cp]
            if y != x and y[0] == x[0] and picked[x][0] in cands[y]:
                parent[find(x)] = find(y)
    comp = {}
    for x in picked:
        comp.setdefault(find(x), []).append(x)
    # unpaired functions of the same file that could take a group's address join it; whichever member is left
    # without an address at the end is the unpaired one
    extras = {}
    for u in units:
        for n, cl in u.candidates.items():
            x = (u.rel, n)
            if x in picked:
                continue
            for cp, ck in cl:
                y = owner.get(cp)
                if y is not None and y[0] == u.rel:
                    cands.setdefault(x, {})[cp] = ck
                    extras.setdefault(find(y), set()).add(x)
    groups = []
    for root, g in comp.items():
        g = g + sorted(extras.get(root, ()))
        if len(g) > 1:
            groups.append(g)
    # a vote of data symbol addresses from everything else
    votes = {}
    ingroup = {x for g in groups for x in g}
    for key, rl in relocs.items():
        if key in ingroup:
            continue
        pc = picked[key][0]
        for off, sn, kind, add, isf in rl:
            if not isf:
                votes.setdefault(sn, {}).setdefault(target(pc, off, kind, add), 0)
                votes[sn][target(pc, off, kind, add)] += 1
    symaddr = {s: max(v, key=v.get) for s, v in votes.items()}
    # and calls into a group's members from everything else say where each one is
    members = {x[1] for x in ingroup}
    incoming = {}
    for key, rl in relocs.items():
        pc = picked[key][0]
        for off, sn, kind, add, isf in rl:
            if isf and sn in members and key[1] != sn:
                tg = target(pc, off, kind, add)
                incoming.setdefault(sn, {}).setdefault(tg, 0)
                incoming[sn][tg] += 1
    relocs_at = {}
    def relocs_for(key, pc):
        # offsets move with padding, so read them from the variant compiled at this address's offset
        k = cands.get(key, {}).get(pc)
        if k is None:
            k = picked[key][1]
        if (key, k) not in relocs_at:
            relocs_at[(key, k)] = function_relocs(unit_of[key[0]].objs[k], key[1])
        return relocs_at[(key, k)]
    def score(key, pc):
        s = incoming.get(key[1], {}).get(pc, 0)
        for off, sn, kind, add, isf in relocs_for(key, pc):
            tg = target(pc, off, kind, add)
            if isf:
                s += where.get(sn) == tg
            else:
                s += symaddr.get(sn) == tg
        return s
    changed = 0
    for g in groups:
        pcs = [picked[x] for x in g if x in picked]
        if len(g) > 7 or len(pcs) < len(g):
            # too many to try every order (the null client's stubs), or more functions than addresses:
            # best-scoring pairs first, keeping the current pairing where nothing says otherwise
            cur = {x: picked[x][0] for x in g if x in picked}
            pairs = sorted(((score(g[i], pcs[j][0]), cur.get(g[i]) == pcs[j][0], i, j)
                            for i in range(len(g)) for j in range(len(pcs)) if pcs[j][0] in cands.get(g[i], {})),
                           reverse=True)
            took_i, took_j, perm = set(), set(), [None] * len(g)
            for sc, same_, i, j in pairs:
                if i not in took_i and j not in took_j:
                    took_i.add(i)
                    took_j.add(j)
                    perm[i] = j
            # members nothing refers to are told apart only by their place among the object's functions: give
            # them their addresses in the file's order, as the exhaustive branch's tie-break does
            def place(x):
                order = unit_of[x[0]].order
                return order.index(x[1]) if x[1] in order else len(order)
            free = [i for i in range(len(g)) if perm[i] is not None and score(g[i], pcs[perm[i]][0]) == 0]
            fi = sorted(free, key=lambda i: place(g[i]))
            fj = sorted((perm[i] for i in free), key=lambda j: pcs[j][0])
            if all(pcs[j][0] in cands.get(g[i], {}) and score(g[i], pcs[j][0]) == 0 for i, j in zip(fi, fj)):
                for i, j in zip(fi, fj):
                    perm[i] = j
        else:
            # ties go to the assignment that keeps the file's order (functions in a group are byte-identical,
            # so where nothing refers to them, their place among the object's functions is all that tells them apart)
            pos = [unit_of[x[0]].order.index(x[1]) for x in g]
            best, perm = None, None
            for p in itertools.permutations(range(len(g))):
                if any(pcs[p[i]][0] not in cands[g[i]] for i in range(len(g))):
                    continue
                sc = sum(score(g[i], pcs[p[i]][0]) for i in range(len(g)))
                inv = sum(1 for i in range(len(g)) for j in range(len(g))
                          if pos[i] < pos[j] and pcs[p[i]][0] > pcs[p[j]][0])
                key = ( sc, -inv )
                if best is None or key > best:
                    best, perm = key, p
        before = {x: picked.get(x) for x in g}
        for i, x in enumerate(g):
            if perm[i] is None:
                picked.pop(x, None)
            else:
                pc = pcs[perm[i]][0]
                picked[x] = (pc, cands[x][pc])
        if any(picked.get(x) != before[x] for x in g):
            changed += 1
    return changed

def longest_increasing(xs):
    """The longest run of XS, [(our index, pc)] in our order, whose pcs increase."""
    best, prev = [], []
    for k, (i, pc) in enumerate(xs):
        j = bisect.bisect_left([xs[b][1] for b in best], pc)
        prev.append(best[j - 1] if j else -1)
        if j == len(best):
            best.append(k)
        else:
            best[j] = k
    out, k = [], best[-1] if best else -1
    while k >= 0:
        out.append(xs[k])
        k = prev[k]
    return out[::-1]


def analyse(srcs, flags, retail, report=None):
    """[Unit], with each function paired: unit.rows is [(name, body, mask, pc or None, state)], where state is
    match, differs, size or extra. Each retail function is claimed once."""
    index = {}
    group = {}
    for g, fs in enumerate(retail.groups):
        for pc, size in fs:
            index.setdefault((size, pc % 16), []).append(pc)
            group[pc] = g
    units = []
    for src in srcs:
        rel = os.path.relpath(src, SRC).replace("\\", "/")
        objs, errs = assemble_variants(src, flags)
        if not objs:
            if report:
                report(rel, errs)
            continue
        u = Unit(rel, objs)
        for k, funcs in u.funcs.items():
            for n, (body, mask) in funcs.items():
                for pc in index.get((len(body), u.natural.get(n) if k == "nat" else k), []):
                    if same(body, mask, retail.code(pc, len(body))):
                        u.candidates.setdefault(n, []).append((pc, k))
        votes = {}
        for n, cands in u.candidates.items():
            for g in {group[pc] for pc, k in cands}:
                votes[g] = votes.get(g, 0) + len(u.funcs[cands[0][1]][n][0])
        u.home = HOME.get(rel, max(votes, key=votes.get) if votes else None)
        units.append(u)
    used = set()
    picked = {}

    def claim(u, n, pc, k):
        used.add(pc)
        picked[(u.rel, n)] = (pc, k)

    def agrees(u, n, pc, k):
        s = u.strs[k].get(n)
        return bool(s) and strings_agree(retail, pc, s)

    def free(u, n, home_only):
        return [(pc, k) for pc, k in u.candidates.get(n, []) if pc not in used and (not home_only or group[pc] == u.home)]

    for home_only, need_strings in ((True, True), (True, False), (False, True), (False, False)):
        for u in units:
            for n in u.order:
                if (u.rel, n) in picked:
                    continue
                c = free(u, n, home_only)
                if need_strings:
                    c = [x for x in c if agrees(u, n, x[0], x[1])]
                elif not home_only:
                    c = [x for x in c if len(u.funcs[x[1]][n][0]) >= MIN_ELSEWHERE]
                if c:
                    claim(u, n, c[0][0], c[0][1])
    disambiguate(units, picked, retail)
    for u in units:
        left = [(pc, size) for pc, size in (retail.groups[u.home] if u.home is not None else []) if pc not in used]
        rest = [n for n in u.order if (u.rel, n) not in picked]
        out = {}
        took_n, took_r = set(), set()
        # first by position: between two matched functions that keep retail's order, the unmatched ones on each
        # side pair in order when there are as many of each (sizes alone pair look-alikes from across the file)
        anchors = longest_increasing([(i, picked[(u.rel, n)][0]) for i, n in enumerate(u.order) if (u.rel, n) in picked])
        bounds = [(-1, 0)] + anchors + [(len(u.order), 1 << 32)]
        at = {n: i for i, n in enumerate(u.order)}
        for (i0, pc0), (i1, pc1) in zip(bounds, bounds[1:]):
            ours = [k for k, n in enumerate(rest) if i0 < at[n] < i1]
            theirs = [j for j, (pc, size) in enumerate(left) if pc0 < pc < pc1]
            if ours and len(ours) == len(theirs):
                for k, j in zip(ours, theirs):
                    took_n.add(k)
                    took_r.add(j)
                    out[rest[k]] = left[j][0]
        pairs = sorted((abs(len(u.funcs[0][n][0]) - size), i, j) for i, n in enumerate(rest) for j, (pc, size) in enumerate(left))
        for d, i, j in pairs:
            if i not in took_n and j not in took_r:
                took_n.add(i)
                took_r.add(j)
                out[rest[i]] = left[j][0]
        u.left = [x for j, x in enumerate(left) if j not in took_r]
        for n in u.order:
            if (u.rel, n) in picked:
                pc, k = picked[(u.rel, n)]
                b, m = u.funcs[k][n]
                u.rows.append((n, b, m, pc, "match"))
            else:
                pc = out.get(n)
                # assembled where retail's copy starts, so its padding is retail's
                b, m = u.funcs[pc % 16 if pc is not None and pc % 16 in u.funcs else 0][n]
                st = "extra" if pc is None else ("differs" if dict(left)[pc] == len(b) else "size")
                u.rows.append((n, b, m, pc, st))
    return units


def show_diff(name, body, retail, pc, size, raw=False):
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.syntax = capstone.CS_OPT_SYNTAX_ATT
    fmt = (lambda i: "%-16s %s %s" % (i.bytes.hex(), i.mnemonic, i.op_str)) if raw else (lambda i: "%s %s" % (i.mnemonic, i.op_str))
    a = [fmt(i) for i in md.disasm(body, 0)]
    b = [fmt(i) for i in md.disasm(retail.code(pc, size), 0)]
    print("== %s: ours %d bytes, retail %#x %d bytes" % (name, len(body), pc, size))
    for l in difflib.unified_diff(a, b, "ours", "retail", lineterm="", n=2):
        print("   " + l[:110])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="*")
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--list", action="store_true", help="list each file's functions that don't match")
    ap.add_argument("--diff", action="append", default=[])
    ap.add_argument("--bytes", action="store_true", help="show each instruction's bytes in --diff")
    ap.add_argument("--flags", default=FLAGS)
    ap.add_argument("--save", action="store_true", help="record what matches (needs a full run)")
    a = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    retail = Retail()
    failed = []

    def report(rel, errs):
        failed.append(rel)
        print("%-30s FAILED: %s" % (rel, errs[0][-90:] if errs else "?"))
        if a.v:
            print("\n".join("    " + x[-130:] for x in errs[:12]))

    units = analyse([os.path.abspath(f) for f in a.files] or sources(), a.flags, retail, report)
    sizes = {pc: size for fs in retail.groups for pc, size in fs}
    group = {pc: g for g, fs in enumerate(retail.groups) for pc, size in fs}
    tot = hit = nbytes = 0
    matched, compared = set(), set()
    for u in units:
        hits = sum(1 for r in u.rows if r[4] == "match")
        compared.update(u.rel + ":" + r[0] for r in u.rows)
        matched.update(u.rel + ":" + r[0] for r in u.rows if r[4] == "match")
        tot += len(u.rows)
        hit += hits
        nbytes += sum(len(r[1]) for r in u.rows if r[4] == "match")
        print("%-30s %4d/%-4d match, object %-3s (%d retail functions)" % (u.rel, hits, len(u.rows), u.home, len(retail.groups[u.home]) if u.home is not None else 0))
        if a.list:
            for n, b, m, pc, st in u.rows:
                if st != "match":
                    print("     %-8s %-42s %6d %s" % (st, n, len(b), "retail %#x %d" % (pc, sizes[pc]) if pc else ""))
                elif group[pc] != u.home:
                    print("     belongs in object %-3d: %-34s %6d retail %#x" % (group[pc], n, len(b), pc))
            for pc, size in u.left:
                print("     unpaired retail %#x %d" % (pc, size))
        for n, b, m, pc, st in u.rows:
            if n in a.diff and pc:
                show_diff(n, b, retail, pc, sizes[pc], a.bytes)
    if not a.files:
        for rel, n, size in compare_assembly(retail) + compare_runtime(retail):
            unit = "functions" if rel.endswith("(functions)") else "bytes"
            print("%-30s %d of %d %s the same" % (rel.replace(" (functions)", ""), n, size, unit))
    print("\n%d functions compiled, %d match (%d bytes); retail has %d functions, %d bytes of them, %d files failed"
          % (tot, hit, nbytes, len(sizes), sum(sizes.values()), len(failed)))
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
